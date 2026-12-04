// Fill out your copyright notice in the Description page of Project Settings.


#include "Spawner.h"
#include "Pasive.h"
#include "Agresive.h"
#include "StrategyPlayer.h"
#include "Resource.h"
#include "GameManager.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/SphereComponent.h"

ASpawner::ASpawner()
{
	// Inicializamos variables con valores por defecto seguros
	SpawnAreaSize = FVector(1000.0f, 1000.0f, 150.0f);
	SpawnerCenterLocation = FVector::ZeroVector;

}

void ASpawner::ShuffleArray(TArray<AStrategyPlayer*>& TargetArray)
{
	const int32 Count = TargetArray.Num();
	if (Count <= 1)
	{
		return;
	}

	AGameManager* GameManager = Cast<AGameManager>(GetOwner());
	for (int32 i = 0; i < Count - 1; ++i)
	{
		const int32 j = FMath::RandRange(i, Count - 1);
		if (i != j)
		{
			if (TargetArray.IsValidIndex(i) && TargetArray.IsValidIndex(j))
			{
				TargetArray.Swap(i, j);
				GameManager->ApplyDailyPenalty(TargetArray[i]);
			}
		}
	}
}

void ASpawner::PushFreeResource(AResource* Resource)
{
	if (!Resource)
	{
		return;
	}

	AGameManager* GameManager = Cast<AGameManager>(GetOwner());
	GameManager->ProcessPlayer(Resource->APlayer1);
	GameManager->ProcessPlayer(Resource->APlayer2);

	SFreeResources.Push(Resource);

	UStaticMeshComponent* Mesh = Resource->FindComponentByClass<UStaticMeshComponent>();
	if (Mesh)
		Mesh->SetSimulatePhysics(true);
}

AResource* ASpawner::PopFreeResource()
{
	if (SActiveResources.Num() == 0)
	{
		return nullptr;
	}

	AResource* Resource = SActiveResources.Pop();
	if (!IsValid(Resource))
	{
		UE_LOG(LogTemp, Warning, TEXT("PopFreeResource: popped invalid resource."));
		return nullptr;
	}

	UStaticMeshComponent* Mesh = Resource->GetMesh();
	FVector BaseLocation = SpawnerCenterLocation.IsZero() ? GetActorLocation() : SpawnerCenterLocation;
	FVector SpawnLocation = BaseLocation + FVector(
		2 * FMath::FRandRange(-SpawnAreaSize.X, SpawnAreaSize.X),
		2 * FMath::FRandRange(-SpawnAreaSize.Y, SpawnAreaSize.Y),
		200.0f
	);
	Resource->SetActorLocation(SpawnLocation);
	if (Mesh)
	{
		Mesh->SetWorldLocation(SpawnLocation);
		Mesh->SetSimulatePhysics(false);
	}

	return Resource;
}

void ASpawner::PushFreePlayer(AStrategyPlayer* Player)
{
	if (!IsValid(Player))
	{
		return;
	}

	SActivePlayers.Pop();

	if (!this->SActivePlayers.IsEmpty())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (!World->GetTimerManager().IsTimerActive(SpawnPlayersTimerHandle))
		{
			AGameManager* GameManager = Cast<AGameManager>(GetOwner());

			World->GetTimerManager().SetTimer(SpawnPlayersTimerHandle, GameManager, &AGameManager::BeginIteration, 2.0f, false);
		}
	}
}

void ASpawner::PushWaitingPlayer(AStrategyPlayer* Player)
{
	if (!IsValid(Player))
	{
		return;
	}
	this->SFreePlayers.Add(Player);
}

void ASpawner::AssignFreePlayers(int32 ResourcesNeed)
{
	UWorld* World = GetWorld();
	if (!World) return;

	AGameManager* GameManager = Cast<AGameManager>(GetOwner());
	if (!GameManager) return;
	
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	FVector BaseLocation = SpawnerCenterLocation.IsZero() ? GetActorLocation() : SpawnerCenterLocation;
	FRotator SpawnRotation = FRotator::ZeroRotator;


	if (ResourcesNeed > SFreeResources.Num())
	{
		if (!GameManager->ResourceClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: ResourceClass is not set, cannot spawn resources."), *GetName());
		}
		else
		{
			const int32 ToSpawn = ResourcesNeed - SFreeResources.Num();
			SFreeResources.Reserve(SFreeResources.Num() + ToSpawn);
			for (int32 i = 0; i < ToSpawn; ++i)
			{
				AResource* NewResource = World->SpawnActor<AResource>(GameManager->ResourceClass, BaseLocation, SpawnRotation, SpawnParams);
				if (NewResource)
				{
					NewResource->SetActorHiddenInGame(true);
					SFreeResources.Push(NewResource);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: Failed to spawn Resource (attempt %d of %d)"), *GetName(), i + 1, ToSpawn);
				}
			}
		}
	}

	const int32 ActivateCount = FMath::Min(ResourcesNeed, SFreeResources.Num());
	for (int32 i = 0; i < ActivateCount; ++i)
	{
		AResource* Resource = SFreeResources.Pop();
		if (IsValid(Resource))
		{
			Resource->SetActorHiddenInGame(false);
			SActiveResources.Push(Resource);
		}
	}

	for (AResource* Remaining : SFreeResources)
	{
		if (IsValid(Remaining))
		{
			Remaining->SetActorHiddenInGame(true);
		}
	}

	for (AAgresive* DeadA : SDeadAgresives)
	{
		if (IsValid(DeadA)) DeadA->SetActorHiddenInGame(true);
	}
	for (APasive* DeadP : SDeadPasives)
	{
		if (IsValid(DeadP)) DeadP->SetActorHiddenInGame(true);
	}

	ShuffleArray(SFreePlayers);
	if (ResourcesNeed <= 0)
	{
		for (AStrategyPlayer* Player : SFreePlayers)
		{
			if (IsValid(Player))
			{
				Player->StopInteraction();
				GameManager->ApplyDailyPenalty(Player);
				GameManager->ProcessPlayer(Player);
			}
		}
		UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: ResourcesNeed is less than or equal to 0, no resources will be spawned."), *GetName());
		if (World)
		{
			World->GetTimerManager().ClearTimer(BeginIterationTimerHandle);
			if (!World->GetTimerManager().IsTimerActive(BeginIterationTimerHandle))
			{
				UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: No resources needed, scheduling BeginIteration in 2 seconds."), *GetName());
				World->GetTimerManager().SetTimer(BeginIterationTimerHandle, GameManager, &AGameManager::BeginIteration, 5.0f, false);
			}
		}
		return;
	}
	TArray<AStrategyPlayer*> PlayersToWait;
	PlayersToWait.Reserve(SFreePlayers.Num());
	while (!SFreePlayers.IsEmpty())
	{
		AStrategyPlayer* Player1 = SFreePlayers.Pop();
		AStrategyPlayer* Player2 = SFreePlayers.IsEmpty() ? nullptr : SFreePlayers.Pop();
		Player1->StopInteraction();
		if (Player2) Player2->StopInteraction();

		AResource* TargetResource = PopFreeResource();
		if (!IsValid(TargetResource))
		{
			if (Player1->GetFitness() > 0)
			{
				PlayersToWait.Push(Player1);
			}
			else
			{
				Player1->SetFitness(GameManager->GetInitialFitness());
				this->KillPlayer(Player1);
			}
			if (Player2 == nullptr)
			{
				continue;
			}
			if (Player2->GetFitness() > 0)
			{
				PlayersToWait.Push(Player2);
			}
			else
			{
				Player2->SetFitness(GameManager->GetInitialFitness());
				this->KillPlayer(Player2);
			}
			continue;
		}

		if (Player2 == nullptr)
		{
			continue;
		}

		if (IsValid(TargetResource))
		{
			TargetResource->SetAsigned(Player1, Player2);
			SActivePlayers.Push(Player1);
			SActivePlayers.Push(Player2);
			GameManager->ProcessPlayers(Player1, Player2);
		}


	}


	if (!PlayersToWait.IsEmpty())
	{
		SFreePlayers.Append(PlayersToWait);
	}
}

void ASpawner::SpawnPlayer(AStrategyPlayer* Player)
{
	if (!IsValid(Player))
	{
		return;
	}

	AGameManager* GameManager = Cast<AGameManager>(GetOwner());

	FVector PlayerLocation = Player->GetInteractionSphere()->GetComponentLocation();

	FVector SpawnLocation = PlayerLocation;
	SpawnLocation.Z += 150.0f;
	SpawnLocation.X += 100.0f;
	FRotator SpawnRotation = FRotator::ZeroRotator;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	UWorld* World = GetWorld();
	if (!World) return;

	auto SpawnOrReuse = [&](bool bAggressive)
		{
			if (bAggressive)
			{
				GameManager->CurrentAgresiveSpawns++;
				++GameManager->CurrentAgresiveAlive;
				if (!SDeadAgresives.IsEmpty())
				{
					AAgresive* ReusedAgresive = nullptr;
					for (AAgresive* Candidate : SDeadAgresives)
					{
						if (IsValid(Candidate))
						{
							ReusedAgresive = Candidate;
							break;
						}
					}

					if (ReusedAgresive)
					{
						ReusedAgresive->StopInteraction();
						ReusedAgresive->SetActorHiddenInGame(false);
						ReusedAgresive->GetInteractionSphere()->SetWorldLocation(SpawnLocation);
						ReusedAgresive->SetSpeed(GameManager->Speed);
						ReusedAgresive->SetFitness(GameManager->GetInitialFitness());
						this->PushWaitingPlayer(ReusedAgresive);
						SDeadAgresives.Remove(ReusedAgresive);
					}

					return;
				}

				if (!GameManager->AgresiveClass)
				{
					UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: AgresiveClass is not set, cannot spawn aggressive player."), *GetName());
					return;
				}

				AStrategyPlayer* NewPlayer = World->SpawnActor<AStrategyPlayer>(GameManager->AgresiveClass, SpawnLocation, SpawnRotation, SpawnParams);
				if (NewPlayer)
				{
					NewPlayer->SetAggresive(true);
					NewPlayer->SetSpeed(GameManager->Speed);
					NewPlayer->SetFitness(GameManager->GetInitialFitness());
					this->PushWaitingPlayer(NewPlayer);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: Failed to spawn aggressive player."), *GetName());
				}
			}
			else
			{
				GameManager->CurrentPasiveSpawns++;
				++GameManager->CurrentPasiveAlive;
				if (!SDeadPasives.IsEmpty())
				{
					APasive* ReusedPasive = nullptr;
					for (APasive* Candidate : SDeadPasives)
					{
						if (IsValid(Candidate))
						{
							ReusedPasive = Candidate;
							break;
						}
					}
					if (ReusedPasive)
					{
						ReusedPasive->StopInteraction();
						ReusedPasive->SetActorHiddenInGame(false);
						ReusedPasive->GetInteractionSphere()->SetWorldLocation(SpawnLocation);
						ReusedPasive->SetSpeed(GameManager->Speed);
						ReusedPasive->SetFitness(GameManager->GetInitialFitness());
						this->PushWaitingPlayer(ReusedPasive);
						SDeadPasives.Remove(ReusedPasive);
					}
					return;
				}

				if (!GameManager->PasiveClass)
				{
					UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: PasiveClass is not set, cannot spawn passive player."), *GetName());
					return;
				}

				AStrategyPlayer* NewPlayer = World->SpawnActor<AStrategyPlayer>(GameManager->PasiveClass, SpawnLocation, SpawnRotation, SpawnParams);
				if (NewPlayer)
				{
					NewPlayer->SetAggresive(false);
					NewPlayer->SetSpeed(GameManager->Speed);
					NewPlayer->SetFitness(GameManager->GetInitialFitness());
					this->PushWaitingPlayer(NewPlayer);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Spawner [%s]: Failed to spawn passive player."), *GetName());
				}
			}
		};

	SpawnOrReuse(Player->IsAggresive());
}

void ASpawner::KillPlayer(AStrategyPlayer* Player)
{
	if (!IsValid(Player))
	{
		return;
	}

	AGameManager* GameManager = Cast<AGameManager>(GetOwner());

	TWeakObjectPtr<AStrategyPlayer> WeakPlayer = Player;

	if (UWorld* World = GetWorld())
	{
		if (!World->GetTimerManager().IsTimerActive(KillPlayersTimerHandle))
		{
			World->GetTimerManager().SetTimer(KillPlayersTimerHandle, [this, WeakPlayer]()
				{
					if (AStrategyPlayer* ResolvedPlayer = WeakPlayer.Get())
					{
						ResolvedPlayer->StopInteraction();
						ResolvedPlayer->KillPlayer();
					}
				}, 1.0f, false);
		}
	}

	if (Player->IsAggresive())
	{
		GameManager->CurrentAgresiveDeaths++;
		GameManager->CurrentAgresiveAlive = FMath::Max(0, GameManager->CurrentAgresiveAlive - 1);

		AAgresive* AsAgg = Cast<AAgresive>(Player);
		if (AsAgg)
		{
			SDeadAgresives.Add(AsAgg);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("KillPlayer: expected AAgresive but cast failed for %s"), *Player->GetName());
		}
	}
	else
	{
		GameManager->CurrentPasiveDeaths++;
		GameManager->CurrentPasiveAlive= FMath::Max(0, GameManager->CurrentPasiveAlive - 1);

		APasive* AsPas = Cast<APasive>(Player);
		if (AsPas)
		{
			SDeadPasives.Add(AsPas);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("KillPlayer: expected APasive but cast failed for %s"), *Player->GetName());
		}
	}
}

void ASpawner::BeginPlay()
{
	Super::BeginPlay();
}
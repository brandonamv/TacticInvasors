// Fill out your copyright notice in the Description page of Project Settings.

#include "GameManager.h"
#include "PlayerProccessor.h"
#include "StrategyPlayer.h"
#include "Spawner.h"
#include "Pasive.h"
#include "Agresive.h"
#include "Resource.h"


// Sets default values
AGameManager::AGameManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

void AGameManager::SetV(int32 NewV)
{
	PlayerProccessor->SetV(FMath::Max(0, PlayerProccessor->GetV() + NewV / 10.0f));
}

void AGameManager::SetC(int32 NewC)
{
	PlayerProccessor->SetC(FMath::Max(0, PlayerProccessor->GetC() + NewC / 10.0f));
}

void AGameManager::SetM(int32 NewM)
{
	PlayerProccessor->SetM(FMath::Max(0, PlayerProccessor->GetM() + NewM / 10.0f));
}

void AGameManager::SetAntLife(int32 NewAntLife)
{
	AntLifeModifier = NewAntLife;
}

void AGameManager::SetDailyPenalty(int32 NewDailyPenalty)
{
	DailyPenaltyModifier = FMath::Max(0, DailyPenaltyModifier + NewDailyPenalty);
}

void AGameManager::SetResources(int32 NewResources)
{
	ResourcesModifier += NewResources;
}

int32 AGameManager::GetCurrentResources() const
{
	return Spawner?Spawner->GetResourcesCount() : 0;
}

void AGameManager::OnInteractionChanged_Implementation()
{
}

void AGameManager::OnGameOver_Implementation()
{
}


void AGameManager::BeginIteration()
{
	if ((!CurrentAgresiveAlive || !CurrentPasiveAlive) && !bIsSimulationMode) {
		OnGameOver();
		return;
	}

	if (CurrentIteration >= MaxIteration)
	{
		OnGameOver();
		return;
	}
	else
	{
		CurrentIteration++;
	}

	EventLog += FString::Printf(TEXT("Iteracion: %d\n"), CurrentIteration);

	if (CurrentAgresiveDeaths > 0)
	{
		EventLog += FString::Printf(TEXT("%s muertes: %d\n"), *PlayerProccessor->Player1Name, CurrentAgresiveDeaths);
	}
	if (CurrentPasiveDeaths > 0)
	{
		EventLog += FString::Printf(TEXT("%s muertes: %d\n"), *PlayerProccessor->Player2Name, CurrentPasiveDeaths);
	}

	if (CurrentAgresiveSpawns > 0)
	{
		EventLog += FString::Printf(TEXT("%s nuevos: %d\n"), *PlayerProccessor->Player1Name, CurrentAgresiveSpawns);
	}
	if (CurrentPasiveSpawns > 0)
	{
		EventLog += FString::Printf(TEXT("%s nuevos: %d\n"), *PlayerProccessor->Player2Name, CurrentPasiveSpawns);
	}

	CurrentAgresiveDeaths = 0;
	CurrentPasiveDeaths = 0;
	CurrentAgresiveSpawns = 0;
	CurrentPasiveSpawns = 0;
	EventLog += "\n";

	OnInteractionChanged();

	int32 ResourcesNeed = 0;
	if (Spawner && PlayerProccessor)
	{
		if (PlayerProccessor->GetResourceFillingType() != 0) {
			ResourcesNeed = CurrentIteration == 0 ? InitialResources : PlayerProccessor->GetResourceIncrement(CurrentIteration,Spawner->GetFreePlayersCount());
		}
		else {
			ResourcesNeed = InitialResources;
		}
		ResourcesNeed += ResourcesModifier;
		Spawner->AssignFreePlayers(ResourcesNeed);
	}

}

float AGameManager::GetInitialFitness()
{
	return PlayerProccessor ? PlayerProccessor->GetI() : 0.0f;
}

void AGameManager::KillPlayer(AStrategyPlayer* APlayer)
{
	if(Spawner && APlayer)
	{
		Spawner->KillPlayer(APlayer);
	}

}
void AGameManager::PushWaitingPlayer(AStrategyPlayer* APlayer)
{
	if (Spawner)
	{
		Spawner->PushWaitingPlayer(APlayer);
	}

}
void AGameManager::SpawnPlayer(AStrategyPlayer* APlayer)
{
	if (Spawner && APlayer)
	{
		Spawner->SpawnPlayer(APlayer);
	}
}
void AGameManager::PushFreeResource(AResource* Resource)
{
	if (Spawner && Resource)
	{
		Spawner->PushFreeResource(Resource);
	}
}

void AGameManager::ProcessPlayers(AStrategyPlayer* Player1, AStrategyPlayer* Player2)
{
	if (PlayerProccessor)
	{
		PlayerProccessor->ProcessPlayers(Player1, Player2);
	}
}
void AGameManager::ProcessPlayer(AStrategyPlayer* Player)
{
	if (PlayerProccessor)
	{
		PlayerProccessor->ProcessPlayer(Player);
	}
}
void AGameManager::ApplyDailyPenalty(AStrategyPlayer* Player)
{
	if (PlayerProccessor)
	{
		PlayerProccessor->DailyPenalty(Player, AntLifeModifier / 10.0f, DailyPenaltyModifier / 10.0f);
		AntLifeModifier = 0;
	}
}
// Called when the game starts or when spawned
void AGameManager::BeginPlay()
{
	Super::BeginPlay();

	if (!PlayerProccessor)
	{
		PlayerProccessor = GetWorld()->SpawnActor<APlayerProccessor>();
		if (PlayerProccessor)
		{
			PlayerProccessor->SetOwner(this);
			PlayerProccessor->Initialize();
			InitialResources = PlayerProccessor->GetInitialResources();
			InitialAgresivePlayers = PlayerProccessor->GetInitialAgresivePlayers();
			InitialPasivePlayers = PlayerProccessor->GetInitialPasivePlayers();
			AgresiveClassName = PlayerProccessor->Player1Name;
			PasiveClassName = PlayerProccessor->Player2Name;
			MaxIteration = PlayerProccessor->GetMaxIteractions();
			Speed = PlayerProccessor->GetSpeed();
		}
	}

	if (!Spawner)
	{
		Spawner = GetWorld()->SpawnActor<ASpawner>();
		if (Spawner)
		{
			Spawner->SetOwner(this);
		}
	}

	OnInteractionChanged();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Spawner;

	for(int32 i = 0; i < InitialResources; ++i)
	{
		FVector SpawnLocation = FVector(FMath::RandRange(-2000.0f, 2000.0f), FMath::RandRange(-2000.0f, 2000.0f), 100.0f);
		FRotator SpawnRotation = FRotator::ZeroRotator;
		
		if (Spawner && ResourceClass)
		{
			AResource* NewResource = GetWorld()->SpawnActor<AResource>(ResourceClass, SpawnLocation, SpawnRotation, SpawnParams);
			if (NewResource)
			{
				NewResource->SetOwner(Spawner);
				Spawner->PushFreeResource(NewResource);
			}
		}
	}

	for(int32 i = 0; i < InitialAgresivePlayers; ++i)
	{
		FVector SpawnLocation = FVector(FMath::RandRange(-1000.0f, 1000.0f), FMath::RandRange(-1000.0f, 1000.0f), 100.0f);
		FRotator SpawnRotation = FRotator::ZeroRotator;
		if (Spawner && AgresiveClass)
		{
			AAgresive* NewAgresive = GetWorld()->SpawnActor<AAgresive>(AgresiveClass, SpawnLocation, SpawnRotation, SpawnParams);
			if (NewAgresive)
			{
				NewAgresive->SetAggresive(true);
				NewAgresive->SetSpeed(Speed);
				NewAgresive->SetFitness(PlayerProccessor->GetI());
				Spawner->PushWaitingPlayer(NewAgresive);
				++CurrentAgresiveAlive;
			}
		}
	}
	for (int32 i = 0; i < InitialPasivePlayers; ++i)
	{
		FVector SpawnLocation = FVector(FMath::RandRange(-1000.0f, 1000.0f), FMath::RandRange(-1000.0f, 1000.0f), 100.0f);
		FRotator SpawnRotation = FRotator::ZeroRotator;
		if (Spawner && PasiveClass)
		{
			APasive* NewPasive = GetWorld()->SpawnActor<APasive>(PasiveClass, SpawnLocation, SpawnRotation, SpawnParams);
			if (NewPasive)
			{
				NewPasive->SetAggresive(false);
				NewPasive->SetSpeed(Speed);
				NewPasive->SetFitness(PlayerProccessor->GetI());
				Spawner->PushWaitingPlayer(NewPasive);
				++CurrentPasiveAlive;
			}
		}
	}
	Spawner->AssignFreePlayers(InitialResources);
}



// Called every frame
void AGameManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}


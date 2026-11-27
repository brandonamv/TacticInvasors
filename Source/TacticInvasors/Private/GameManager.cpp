// Fill out your copyright notice in the Description page of Project Settings.

#include "PlayerProccessor.h"
#include "Spawner.h"
#include "GameManager.h"

// Sets default values
AGameManager::AGameManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	if (!PlayerProccessor)
	{
		PlayerProccessor = GetWorld()->SpawnActor<APlayerProccessor>();
		if (PlayerProccessor)
		{
			PlayerProccessor->SetOwner(this);
			PlayerProccessor->Initialize();
			InitialAgresivePlayers = PlayerProccessor->GetInitialAgresivePlayers();
			InitialPasivePlayers = PlayerProccessor->GetInitialPasivePlayers();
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

}

void AGameManager::SetV(int32 NewV)
{
}

void AGameManager::SetC(int32 NewC)
{
}

void AGameManager::SetI(int32 NewI)
{
}

void AGameManager::SetAntLife(int32 NewAntLife)
{
}

void AGameManager::SetResources(int32 NewResources)
{
}

void AGameManager::OnInteractionChanged_Implementation()
{
	// Add your C++ logic for when the interaction changes here.
	// This function will be called if the Blueprint does not override the event,
	// or if the Blueprint explicitly calls the parent implementation.
}


// Called when the game starts or when spawned
void AGameManager::BeginPlay()
{
	Super::BeginPlay();

}

// Called every frame
void AGameManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}


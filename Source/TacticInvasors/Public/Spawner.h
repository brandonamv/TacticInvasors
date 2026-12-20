// Fill out your copyright notice in the Description page of Project Settings.

#pragma once



#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Spawner.generated.h"

class APasive;
class AAgresive;
class AResource;
class AStrategyPlayer;

UCLASS()
class TACTICINVASORS_API ASpawner : public AInfo
{
	GENERATED_BODY()

public:
    ASpawner();

    void AssignFreePlayers(int32 ResourcesNeed);

    void PushFreeResource(AResource* Resource);
    AResource* PopFreeResource();

	void PushFreePlayer(AStrategyPlayer* Player);
	void PushWaitingPlayer(AStrategyPlayer* Player);

    void SpawnPlayer(AStrategyPlayer* Player);
	void KillPlayer(AStrategyPlayer* Player);

	int32 GetFreePlayersCount() const { return SFreePlayers.Num(); }
	int32 GetResourcesCount() const { return CurrentResources; }

protected:
    virtual void BeginPlay() override;

public:

    // Tamaño del área tridimensional de spawn
    UPROPERTY()
    FVector SpawnAreaSize;

    // Ubicación central del spawner en el mapa (ya que AInfo no tiene componente visual)
    UPROPERTY()
    FVector SpawnerCenterLocation;

private:
    FTimerHandle BeginIterationTimerHandle;
    FTimerHandle SpawnPlayersTimerHandle;
    FTimerHandle DeathPlayersTimerHandle;
	FTimerHandle KillPlayersTimerHandle;

	UPROPERTY()
    int32 CurrentResources = 0;


	void ShuffleArray(TArray<AStrategyPlayer*>& TargetArray);

    UPROPERTY()
    TArray<AResource*> SFreeResources;

    UPROPERTY()
    TArray<AResource*> SActiveResources;

    UPROPERTY()
    TArray<AStrategyPlayer*> SFreePlayers;

    UPROPERTY()
    TArray<AStrategyPlayer*> SActivePlayers;
	

    UPROPERTY()
	TSet<APasive*> SDeadPasives;

    UPROPERTY()
    TSet<AAgresive*> SDeadAgresives;
};

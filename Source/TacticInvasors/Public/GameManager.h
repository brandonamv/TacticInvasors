// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameManager.generated.h"

class APlayerProccessor;
class AStrategyPlayer;
class ASpawner;

class APasive;
class AAgresive;
class AResource;

UCLASS()
class TACTICINVASORS_API AGameManager : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AGameManager();


	// Tipo de actor a spawnear (configurable desde Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Config")
	TSubclassOf<APasive> PasiveClass;
	// Tipo de actor a spawnear (configurable desde Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Config")
	TSubclassOf<AAgresive> AgresiveClass;
	// Tipo de actor a spawnear (configurable desde Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Config")
	TSubclassOf<AResource> ResourceClass;

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetV(int32 NewV);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetC(int32 NewC);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetM(int32 NewM);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetAntLife(int32 NewAntLife);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetDailyPenalty(int32 NewDailyPenalty);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetResources(int32 NewResources);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	int32 GetCurrentResources() const;

	UFUNCTION(BlueprintNativeEvent, Category = "GameManager")
	void OnInteractionChanged();

	UFUNCTION(BlueprintNativeEvent, Category = "GameManager")
	void OnGameOver();


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameConfig")
	bool bIsSupremacyMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameConfig")
	bool bIsSimulationMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameConfig")
	float Speed;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	int32 MaxIteration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	FString PasiveClassName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	FString AgresiveClassName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	FString MatrixConfig = "";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	FString EventLog = "";
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentIteration = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentAgresiveAlive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentPasiveAlive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentAgresiveDeaths;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentPasiveDeaths;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentAgresiveSpawns;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	int32 CurrentPasiveSpawns;

	float GetInitialFitness();

	void KillPlayer(AStrategyPlayer* APlayer);
	void PushWaitingPlayer(AStrategyPlayer* APlayer);
	void SpawnPlayer(AStrategyPlayer* APlayer);
	void PushFreeResource(AResource* Resource);
	void BeginIteration();

	void ProcessPlayers(AStrategyPlayer* Player1, AStrategyPlayer* Player2);
	void ProcessPlayer(AStrategyPlayer* Player);
	void ApplyDailyPenalty(AStrategyPlayer* Player);

protected:

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY()
	APlayerProccessor* PlayerProccessor;

	UPROPERTY()
	ASpawner* Spawner;

	UPROPERTY()
	int32 ResourcesModifier = 0;
	UPROPERTY()
	int32 AntLifeModifier = 0;
	UPROPERTY()
	int32 DailyPenaltyModifier = 0;

	int32 InitialPasivePlayers;
	int32 InitialAgresivePlayers;
	int32 InitialResources;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
};

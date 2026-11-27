// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameManager.generated.h"

class APlayerProccessor;
class ASpawner;

UCLASS()
class TACTICINVASORS_API AGameManager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AGameManager();

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetV(int32 NewV);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetC(int32 NewC);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetI(int32 NewI);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetAntLife(int32 NewAntLife);

	UFUNCTION(BlueprintCallable, Category = "GameManager")
	void SetResources(int32 NewResources);

	UFUNCTION(BlueprintNativeEvent, Category = "GameManager")
	void OnInteractionChanged();


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameConfig")
	bool bIsSupremacyMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameConfig")
	float Speed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	int32 CurrentIteration=0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	int32 MaxIteration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	int32 CurrentAgresivesAlive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	int32 CurrentPasiveAlive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	FString PasiveClassName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	FString AgresiveClassName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameData")
	FString MatrixConfig= "";
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager/GameStats")
	FString EventLog = "";


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY()
	APlayerProccessor* PlayerProccessor;

	UPROPERTY()
	ASpawner* Spawner;

	int32 InitialPasivePlayers;
	int32 InitialAgresivePlayers;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};

#include "StrategyPlayer.h"
#include "Resource.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BillboardComponent.h" // Required for UBillboardComponent

AStrategyPlayer::AStrategyPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AStrategyPlayer::InitializeAgent(AResource* Target)
{

	TargetResource = Target;
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	if (TargetResource)
	{
		bHasTarget = true;
	}
}

void AStrategyPlayer::PlayInteraction(bool isAgresive)
{
	if (!UwSameInteraction || !UwDistinctInteraction)
	{
		UE_LOG(LogTemp, Error, TEXT("[%s]: PlayInteraction: One of the interaction billboards is null. Verify initialization in BeginPlay."), *GetName());
		return;
	}

	SetActorLocation(InteractionSphere->GetComponentLocation());

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
			{
				const FVector CameraRight = CameraManager->GetActorRightVector();
				const FVector CameraUp = CameraManager->GetActorUpVector();

				const float OffsetRight = 45.0f;
				const float OffsetUp = 120.0f;

				const FVector TargetLocation = InteractionSphere->GetComponentLocation()
					+ (CameraRight * OffsetRight)
					+ (CameraUp * OffsetUp);

				this->UwDistinctInteraction->SetWorldLocation(TargetLocation);
				this->UwSameInteraction->SetWorldLocation(TargetLocation);
			}
		}
	}

	this->UwDeathInteraction->SetHiddenInGame(true); // Hide the death interaction billboard
	if (bIsAgresive == isAgresive)
	{
		this->UwSameInteraction->SetHiddenInGame(false); // Show the 'same' interaction billboard
		PlayerState = EPlayerState::SAME;
	}
	else {
		this->UwDistinctInteraction->SetHiddenInGame(false); // Show the 'distinct' interaction billboard
		PlayerState = EPlayerState::DISTINCT;
	}
}

void AStrategyPlayer::StopInteraction()
{
	if (!UwDistinctInteraction || !UwSameInteraction || !UwDeathInteraction)
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s]: StopInteraction: One of the interaction billboards is null. Cannot hide."), *GetName());
		return;
	}
	PlayerState = EPlayerState::IDLE;
	this->UwDistinctInteraction->SetHiddenInGame(true);
	this->UwSameInteraction->SetHiddenInGame(true);
	this->UwDeathInteraction->SetHiddenInGame(true);
}

void AStrategyPlayer::KillPlayer()
{
	if (!UwDeathInteraction)
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s]: KillPlayer: Death interaction billboard is null. Cannot show."), *GetName());
		return;
	}
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
			{
				const FVector CameraRight = CameraManager->GetActorRightVector();
				const FVector CameraUp = CameraManager->GetActorUpVector();

				// Ajusta estas magnitudes en unidades Unreal
				const float OffsetRight = 45.0f;
				const float OffsetUp = 120.0f;

				const FVector TargetLocation = InteractionSphere->GetComponentLocation()
					+ (CameraRight * OffsetRight)
					+ (CameraUp * OffsetUp);

				this->UwDeathInteraction->SetWorldLocation(TargetLocation);
				
			}
		}
	}
	SetActorLocation(InteractionSphere->GetComponentLocation());
	this->UwDeathInteraction->SetHiddenInGame(false); 
	PlayerState = EPlayerState::DEATH;
}

void AStrategyPlayer::BeginPlay()
{
	Super::BeginPlay();

	InteractionSphere = FindComponentByClass<USphereComponent>();
	
	// Buscar y asignar UwDistinctInteraction como UBillboardComponent
	UBillboardComponent* DistinctInteractionBillboardComponent = FindComponentByTag<UBillboardComponent>(FName("DistinctInteraction"));
	if (DistinctInteractionBillboardComponent)
	{
		UwDistinctInteraction = DistinctInteractionBillboardComponent;
		if (UwDistinctInteraction)
		{
			UwDistinctInteraction->SetHiddenInGame(true); 
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[%s]: DistinctInteractionBillboardComponent with tag 'DistinctInteraction' NOT FOUND."), *GetName());
	}

	// Buscar y asignar UwSameInteraction como UBillboardComponent
	UBillboardComponent* SameInteractionBillboardComponent = FindComponentByTag<UBillboardComponent>(FName("SameInteraction"));
	if (SameInteractionBillboardComponent)
	{
		UwSameInteraction = SameInteractionBillboardComponent;
		if (UwSameInteraction)
		{
			UwSameInteraction->SetHiddenInGame(true);
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[%s]: SameInteractionBillboardComponent with tag 'SameInteraction' NOT FOUND."), *GetName());
	}

	UBillboardComponent* DeathInteractionBillboardComponent = FindComponentByTag<UBillboardComponent>(FName("DeathInteraction"));
	if (DeathInteractionBillboardComponent)
	{
		UwDeathInteraction = DeathInteractionBillboardComponent;
		if (UwDeathInteraction)
		{
			UwDeathInteraction->SetHiddenInGame(true); 
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[%s]: DeathInteractionBillboardComponent with tag 'DeathInteraction' NOT FOUND."), *GetName());
	}
}

void AStrategyPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(TargetResource) || !IsValid(InteractionSphere) || !bHasTarget)
	{
		if (IsValid(InteractionSphere) && InteractionSphere->IsSimulatingPhysics())
		{
			InteractionSphere->SetPhysicsLinearVelocity(FVector::ZeroVector);
			InteractionSphere->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}

		return;
	}

	const FVector CurrentPhysicalLocation = InteractionSphere->GetComponentLocation();
	const FVector GoalLocation = TargetResource->GetActorLocation();

	const float Distance = FVector::Dist(CurrentPhysicalLocation, GoalLocation);
	const float StopDistance = 250.0f;

	if (Distance <= StopDistance)
	{
		if (InteractionSphere->IsSimulatingPhysics())
		{
			InteractionSphere->SetPhysicsLinearVelocity(FVector::ZeroVector);
			InteractionSphere->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			InteractionSphere->SetSimulatePhysics(false);
		}

		InteractionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		TargetResource->SetTaked(this);
		bHasTarget = false;
		return;
	}

	const FVector Direction = (GoalLocation - CurrentPhysicalLocation).GetSafeNormal();

	const float MovementSpeed = 500.0f * ASpeed;
	FVector TargetVelocity = Direction * MovementSpeed;

	TargetVelocity.Z = InteractionSphere->GetComponentVelocity().Z;

	InteractionSphere->SetWorldRotation(TargetVelocity.Rotation());

	if (!InteractionSphere->IsSimulatingPhysics())
	{
		InteractionSphere->SetSimulatePhysics(true);
	}

	InteractionSphere->SetPhysicsLinearVelocity(TargetVelocity);
}
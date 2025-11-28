// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusRespawnComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"
#include "Engine/World.h"

// Custom Includes
#include "Proximus/Character/ProximusHeroBase.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "ProximusHealthComponent.h"

UProximusRespawnComponent::UProximusRespawnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);

	// Default values
	BaseRespawnTime = 5.0f;
	RespawnTimePerLevel = 2.0f;
	MaxRespawnTime = 60.0f;
	bAutoRespawn = true;

	bIsRespawning = false;
	RespawnTime = 0.0f;
	RespawnStartTime = 0.0f;
	RespawnLocation = FVector::ZeroVector;
}

void UProximusRespawnComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UProximusRespawnComponent, bIsRespawning);
	DOREPLIFETIME(UProximusRespawnComponent, RespawnTime);
	DOREPLIFETIME(UProximusRespawnComponent, RespawnLocation);
}

void UProximusRespawnComponent::BeginPlay()
{
	Super::BeginPlay();

	// Set default respawn location to owner's start location
	if (GetOwner())
	{
		RespawnLocation = GetOwner()->GetActorLocation();
	}

	// Bind to health component death event (delayed)
	FTimerHandle BindTimer;
	GetWorld()->GetTimerManager().SetTimer(BindTimer, [this]()
	{
		if (UProximusHealthComponent* HealthComp = GetOwner()->FindComponentByClass<UProximusHealthComponent>())
		{
			HealthComp->OnDeath.AddDynamic(this, &UProximusRespawnComponent::OnOwnerDeath);
		}
	}, 0.1f, false);
}

void UProximusRespawnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsRespawning)
	{
		float RemainingTime = GetRemainingRespawnTime();
		OnRespawnTimerUpdated.Broadcast(RemainingTime);
	}
}

void UProximusRespawnComponent::StartRespawn()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		ServerStartRespawn();
		return;
	}

	if (bIsRespawning)
	{
		return;
	}

	bIsRespawning = true;
	RespawnTime = CalculateRespawnTime();
	RespawnStartTime = GetWorld()->GetTimeSeconds();

	// Broadcast event
	OnRespawnStarted.Broadcast(RespawnTime);

	// Set respawn timer
	GetWorld()->GetTimerManager().SetTimer(
		RespawnTimerHandle,
		this,
		&UProximusRespawnComponent::PerformRespawn,
		RespawnTime,
		false
	);

	UE_LOG(LogTemp, Log, TEXT("Respawn started for %s, time: %.1f seconds"), *GetOwner()->GetName(), RespawnTime);
}

void UProximusRespawnComponent::CancelRespawn()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	if (!bIsRespawning)
	{
		return;
	}

	bIsRespawning = false;
	GetWorld()->GetTimerManager().ClearTimer(RespawnTimerHandle);

	UE_LOG(LogTemp, Log, TEXT("Respawn cancelled for %s"), *GetOwner()->GetName());
}

float UProximusRespawnComponent::GetRemainingRespawnTime() const
{
	if (!bIsRespawning)
	{
		return 0.0f;
	}

	float CurrentTime = GetWorld()->GetTimeSeconds();
	float ElapsedTime = CurrentTime - RespawnStartTime;
	return FMath::Max(0.0f, RespawnTime - ElapsedTime);
}

void UProximusRespawnComponent::SetRespawnLocation(const FVector& Location)
{
	RespawnLocation = Location;
}

void UProximusRespawnComponent::PerformRespawn()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	bIsRespawning = false;

	// Respawn the owner
	if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(GetOwner()))
	{
		// Restore health to full
		if (UProximusHealthComponent* HealthComp = Hero->FindComponentByClass<UProximusHealthComponent>())
		{
			HealthComp->Revive();
		}

		// Teleport to respawn location
		Hero->SetActorLocation(RespawnLocation);
		Hero->SetActorRotation(FRotator::ZeroRotator);

		// Re-enable collision and visibility
		Hero->SetActorEnableCollision(true);
		Hero->SetActorHiddenInGame(false);

		// Restore movement
		if (UCharacterMovementComponent* Movement = Hero->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Walking);
		}

		UE_LOG(LogTemp, Log, TEXT("Respawned %s at %s"), *Hero->GetName(), *RespawnLocation.ToString());
	}

	// Broadcast event
	OnRespawnCompleted.Broadcast();

	// Play effects
	MulticastPlayRespawnEffects();
}

float UProximusRespawnComponent::CalculateRespawnTime() const
{
	float Time = BaseRespawnTime;

	// Add time based on level
	if (AProximusPlayerState* PS = GetOwner()->GetPlayerState<AProximusPlayerState>())
	{
		int32 Level = PS->GetLevel();
		Time += (Level - 1) * RespawnTimePerLevel;
	}

	// Cap at max respawn time
	Time = FMath::Min(Time, MaxRespawnTime);

	return Time;
}

	// 빠진 함수 구현 추가
	void OnOwnerDeath(AActor* Instigator)
	{
		if (bAutoRespawn)
		{
			StartRespawn();
		}
	}

void UProximusRespawnComponent::OnRep_IsRespawning()
{
	if (bIsRespawning)
	{
		OnRespawnStarted.Broadcast(RespawnTime);
	}
	else
	{
		OnRespawnCompleted.Broadcast();
	}
}

void UProximusRespawnComponent::ServerStartRespawn_Implementation()
{
	StartRespawn();
}

void UProximusRespawnComponent::MulticastPlayRespawnEffects_Implementation()
{
	// Play respawn VFX and SFX
}
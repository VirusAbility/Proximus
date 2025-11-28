// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusPlayerController.h"
#include "AbilitySystemComponent.h"
#include "Proximus/Character/ProximusHeroBase.h"
#include "Proximus/GameFramework/ProximusCheatManager.h"

AProximusPlayerController::AProximusPlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	// Set cheat manager class
	CheatClass = UProximusCheatManager::StaticClass();
}

void AProximusPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// Set input mode
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void AProximusPlayerController::CastAbilityAtLocation(int32 AbilityIndex, const FVector& TargetLocation)
{
	AProximusHeroBase* Hero = Cast<AProximusHeroBase>(GetPawn());
	if (!Hero)
	{
		return;
	}

	UAbilitySystemComponent* ASC = Hero->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	// Create target data
	FGameplayEventData EventData;
	FHitResult HitResult;
	HitResult.Location = TargetLocation;

	FGameplayAbilityTargetDataHandle TargetData;
	FGameplayAbilityTargetData_SingleTargetHit* NewData = new FGameplayAbilityTargetData_SingleTargetHit(HitResult);
	TargetData.Add(NewData);
	EventData.TargetData = TargetData;

	// Determine ability tag based on index
	FName AbilityTagName;
	switch (AbilityIndex)
	{
	case 0: AbilityTagName = FName("Ability.Input.Q"); break;
	case 1: AbilityTagName = FName("Ability.Input.E"); break;
	case 2: AbilityTagName = FName("Ability.Input.R"); break;
	case 3: AbilityTagName = FName("Ability.Input.RMB"); break;
	default: return;
	}

	// Trigger ability
	FGameplayTagContainer TagContainer;
	TagContainer.AddTag(FGameplayTag::RequestGameplayTag(AbilityTagName));
	ASC->TryActivateAbilitiesByTag(TagContainer);
}

FVector AProximusPlayerController::GetMouseWorldPosition() const
{
	FHitResult HitResult;
	GetHitResultUnderCursor(ECC_Visibility, false, HitResult);

	if (HitResult.bBlockingHit)
	{
		return HitResult.Location;
	}

	return FVector::ZeroVector;
}
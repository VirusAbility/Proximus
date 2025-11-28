// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ProximusPlayerController.generated.h"

UCLASS()
class PROXIMUS_API AProximusPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AProximusPlayerController();

	virtual void BeginPlay() override;

	// Ability casting
	UFUNCTION(BlueprintCallable, Category = "Abilities")
	void CastAbilityAtLocation(int32 AbilityIndex, const FVector& TargetLocation);

	// Utility
	UFUNCTION(BlueprintCallable, Category = "Utility")
	FVector GetMouseWorldPosition() const;

protected:
	// Cheat Manager
	UPROPERTY(EditDefaultsOnly, Category = "Cheats")
	TSubclassOf<class UCheatManager> CheatClass;
};
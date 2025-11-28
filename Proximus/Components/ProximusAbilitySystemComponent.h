// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "ProximusAbilitySystemComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FReceivedDamageDelegate, UProximusAbilitySystemComponent*, SourceASC, float, UnmitigatedDamage, float, MitigatedDamage);

UCLASS()
class PROXIMUS_API UProximusAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	UProximusAbilitySystemComponent();

	// Delegates
	FReceivedDamageDelegate ReceivedDamage;

	// Ability Input Binding
	void AbilityInputTagPressed(const FGameplayTag& InputTag);
	void AbilityInputTagReleased(const FGameplayTag& InputTag);

	// Ability Management
	void AddCharacterAbilities(const TArray<TSubclassOf<class UProximusGameplayAbility>>& StartupAbilities);
	void RemoveCharacterAbilities(const TArray<TSubclassOf<class UProximusGameplayAbility>>& AbilitiesToRemove);

	// Ability Level
	int32 GetAbilityLevel(TSubclassOf<class UProximusGameplayAbility> AbilityClass);
	void SetAbilityLevel(TSubclassOf<class UProximusGameplayAbility> AbilityClass, int32 NewLevel);

	// Effect Application
	void ApplyEffectToSelf(TSubclassOf<class UGameplayEffect> GameplayEffectClass, float Level = 1.0f);

	// Status Queries
	bool IsAlive() const;
	virtual bool HasMatchingGameplayTag(FGameplayTag TagToCheck) const override;
	virtual bool HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	virtual bool HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;

	// Cooldown
	float GetCooldownTimeRemaining(const FGameplayAbilitySpecHandle& AbilitySpecHandle) const;
	float GetCooldownTimeRemainingByTag(FGameplayTag CooldownTag) const;

	// Effects
	void RemoveActiveEffectsWithTags(const FGameplayTagContainer& Tags);
	void RemoveActiveEffectsWithGrantedTags(const FGameplayTagContainer& Tags);

protected:
	// Ability Handles for quick access
	TArray<FGameplayAbilitySpecHandle> CharacterAbilityHandles;

	// Input tracking
	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilityInputBindings;

	// Helpers
	FGameplayAbilitySpecHandle FindAbilitySpecHandleForClass(TSubclassOf<UGameplayAbility> AbilityClass);
};
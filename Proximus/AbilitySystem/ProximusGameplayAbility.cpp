// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusGameplayAbility.h"
#include "AbilitySystemComponent.h"

// Custom Includes
#include "Proximus/Components/ProximusAbilitySystemComponent.h"
#include "ProximusAttributeSet.h"
#include "Proximus/Character/ProximusHeroBase.h"
#include "Proximus/Player/ProximusPlayerState.h"

UProximusGameplayAbility::UProximusGameplayAbility()
{
	// Default values
	AbilityType = EProximusAbilityType::Basic;
	TargetType = EProximusAbilityTargetType::NoTarget;
	DamageType = EProximusDamageType::Physical;

	MaxLevel = 4;
	UnlockHeroLevel = 1;
	CurrentLevel = 0;

	AttackPowerScaling = 0.0f;
	AbilityPowerScaling = 1.0f;

	// Default activation settings
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UProximusGameplayAbility::CanLevelUp() const
{
	if (CurrentLevel >= MaxLevel)
	{
		return false;
	}

	AProximusHeroBase* Hero = GetHeroOwner();
	if (!Hero)
	{
		return false;
	}

	AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>();
	if (!PS)
	{
		return false;
	}

	// Check hero level requirement
	int32 HeroLevel = (int32) PS->GetLevel();
	if (HeroLevel < UnlockHeroLevel)
	{
		return false;
	}

	// Check if player has skill points
	int32 SkillPoints = PS->GetSkillPoints();
	return SkillPoints > 0;
}

void UProximusGameplayAbility::LevelUpAbility()
{
	if (!CanLevelUp())
	{
		return;
	}

	CurrentLevel++;

	// Consume skill point
	AProximusHeroBase* Hero = GetHeroOwner();
	if (Hero)
	{
		if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
		{
			PS->AddSkillPoints(-1);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Ability leveled up to %d"), CurrentLevel);
}

float UProximusGameplayAbility::GetCastRange() const
{
	return GetValueAtLevel(CastRangePerLevel, CurrentLevel);
}

float UProximusGameplayAbility::GetRadius() const
{
	return GetValueAtLevel(RadiusPerLevel, CurrentLevel);
}

float UProximusGameplayAbility::GetManaCost() const
{
	return GetValueAtLevel(ManaCostPerLevel, CurrentLevel);
}

float UProximusGameplayAbility::GetCooldown() const
{
	return GetValueAtLevel(CooldownPerLevel, CurrentLevel);
}

float UProximusGameplayAbility::GetAbilityDamage() const
{
	float BaseDamage = GetValueAtLevel(BaseDamagePerLevel, CurrentLevel);

	AProximusHeroBase* Hero = GetHeroOwner();
	if (!Hero)
	{
		return BaseDamage;
	}

	UAbilitySystemComponent* ASC = Hero->GetAbilitySystemComponent();
	if (!ASC)
	{
		return BaseDamage;
	}

	// Get attributes
	const UProximusAttributeSet* AttributeSet = ASC->GetSet<UProximusAttributeSet>();
	if (!AttributeSet)
	{
		return BaseDamage;
	}

	float PhysicalDamage = AttributeSet->GetPhysicalDamage();
	float EnergyDamage = AttributeSet->GetEnergyDamage();

	// Calculate total damage based on damage type
	float TotalDamage = BaseDamage;
	
	if (DamageType == EProximusDamageType::Physical)
	{
		TotalDamage += PhysicalDamage * AttackPowerScaling;
	}
	else if (DamageType == EProximusDamageType::Magical)
	{
		TotalDamage += EnergyDamage * AbilityPowerScaling;
	}

	return TotalDamage;
}

AProximusHeroBase* UProximusGameplayAbility::GetHeroOwner() const
{
	return Cast<AProximusHeroBase>(GetAvatarActorFromActorInfo());
}

UProximusAbilitySystemComponent* UProximusGameplayAbility::GetProximusASC() const
{
	return Cast<UProximusAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
}

float UProximusGameplayAbility::GetValueAtLevel(const TArray<float>& Values, int32 Level) const
{
	if (Values.Num() == 0)
	{
		return 0.0f;
	}

	int32 Index = FMath::Clamp(Level - 1, 0, Values.Num() - 1);
	return Values[Index];
}
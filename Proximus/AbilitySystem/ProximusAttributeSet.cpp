// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusAttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"

UProximusAttributeSet::UProximusAttributeSet()
{
	// Initialize default values
}

void UProximusAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, HealthRegen, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, ManaRegen, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, PhysicalDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, EnergyDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, AttackSpeed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CriticalChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CriticalDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Lifesteal, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, PhysicalArmor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, EnergyArmor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, PhysicalPenetration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, EnergyPenetration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, MovementSpeed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CooldownReduction, COND_None, REPNOTIFY_Always);
}

void UProximusAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	// Clamp Health
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}

	// Clamp Mana
	if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}

	// Clamp percentages (0-100%)
	if (Attribute == GetCriticalChanceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 100.0f);
	}

	if (Attribute == GetLifestealAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 100.0f);
	}

	if (Attribute == GetCooldownReductionAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 80.0f); // Max 80% CDR
	}

	// Clamp MovementSpeed
	if (Attribute == GetMovementSpeedAttribute())
	{
		NewValue = FMath::Max(NewValue, 100.0f); // Minimum movement speed
	}
}

void UProximusAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// Handle IncomingDamage
	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float LocalIncomingDamage = GetIncomingDamage();
		SetIncomingDamage(0.0f);

		if (LocalIncomingDamage > 0.0f)
		{
			const float NewHealth = GetHealth() - LocalIncomingDamage;
			SetHealth(FMath::Clamp(NewHealth, 0.0f, GetMaxHealth()));
		}
	}

	// Handle IncomingHealing
	if (Data.EvaluatedData.Attribute == GetIncomingHealingAttribute())
	{
		const float LocalIncomingHealing = GetIncomingHealing();
		SetIncomingHealing(0.0f);

		if (LocalIncomingHealing > 0.0f)
		{
			const float NewHealth = GetHealth() + LocalIncomingHealing;
			SetHealth(FMath::Clamp(NewHealth, 0.0f, GetMaxHealth()));
		}
	}

	// Clamp current values after effect execution
	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}

	if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
	}
}

void UProximusAttributeSet::AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute,
	const FGameplayAttributeData& MaxAttribute, float NewMaxValue,
	const FGameplayAttribute& AffectedAttributeProperty) const
{
	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	const float CurrentMaxValue = MaxAttribute.GetCurrentValue();
	if (!FMath::IsNearlyEqual(CurrentMaxValue, NewMaxValue) && ASC)
	{
		const float CurrentValue = AffectedAttribute.GetCurrentValue();
		float NewDelta = (CurrentMaxValue > 0.0f) ? (CurrentValue * NewMaxValue / CurrentMaxValue) - CurrentValue : NewMaxValue;

		ASC->ApplyModToAttributeUnsafe(AffectedAttributeProperty, EGameplayModOp::Additive, NewDelta);
	}
}

void UProximusAttributeSet::OnMaxHealthChanged(const FOnAttributeChangeData& Data)
{
	// Adjust current health proportionally
	AdjustAttributeForMaxChange(Health, MaxHealth, Data.NewValue, GetHealthAttribute());
}

// Replication callbacks
void UProximusAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Health, OldHealth);
}

void UProximusAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, MaxHealth, OldMaxHealth);
}

void UProximusAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Mana, OldMana);
}

void UProximusAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, MaxMana, OldMaxMana);
}

void UProximusAttributeSet::OnRep_HealthRegen(const FGameplayAttributeData& OldHealthRegen)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, HealthRegen, OldHealthRegen);
}

void UProximusAttributeSet::OnRep_ManaRegen(const FGameplayAttributeData& OldManaRegen)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, ManaRegen, OldManaRegen);
}

void UProximusAttributeSet::OnRep_PhysicalDamage(const FGameplayAttributeData& OldPhysicalDamage)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, PhysicalDamage, OldPhysicalDamage);
}

void UProximusAttributeSet::OnRep_EnergyDamage(const FGameplayAttributeData& OldEnergyDamage)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, EnergyDamage, OldEnergyDamage);
}

void UProximusAttributeSet::OnRep_AttackSpeed(const FGameplayAttributeData& OldAttackSpeed)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, AttackSpeed, OldAttackSpeed);
}

void UProximusAttributeSet::OnRep_CriticalChance(const FGameplayAttributeData& OldCriticalChance)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CriticalChance, OldCriticalChance);
}

void UProximusAttributeSet::OnRep_CriticalDamage(const FGameplayAttributeData& OldCriticalDamage)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CriticalDamage, OldCriticalDamage);
}

void UProximusAttributeSet::OnRep_Lifesteal(const FGameplayAttributeData& OldLifesteal)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Lifesteal, OldLifesteal);
}

void UProximusAttributeSet::OnRep_PhysicalArmor(const FGameplayAttributeData& OldPhysicalArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, PhysicalArmor, OldPhysicalArmor);
}

void UProximusAttributeSet::OnRep_EnergyArmor(const FGameplayAttributeData& OldEnergyArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, EnergyArmor, OldEnergyArmor);
}

void UProximusAttributeSet::OnRep_PhysicalPenetration(const FGameplayAttributeData& OldPhysicalPenetration)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, PhysicalPenetration, OldPhysicalPenetration);
}

void UProximusAttributeSet::OnRep_EnergyPenetration(const FGameplayAttributeData& OldEnergyPenetration)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, EnergyPenetration, OldEnergyPenetration);
}

void UProximusAttributeSet::OnRep_MovementSpeed(const FGameplayAttributeData& OldMovementSpeed)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, MovementSpeed, OldMovementSpeed);
}

void UProximusAttributeSet::OnRep_CooldownReduction(const FGameplayAttributeData& OldCooldownReduction)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CooldownReduction, OldCooldownReduction);
}
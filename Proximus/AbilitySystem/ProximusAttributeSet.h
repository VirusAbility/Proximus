// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ProximusAttributeSet.generated.h"

// Uses macros from AttributeSet.h
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class PROXIMUS_API UProximusAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UProximusAttributeSet();

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Primary Attributes
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Primary", ReplicatedUsing = OnRep_Health)
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Primary", ReplicatedUsing = OnRep_MaxHealth)
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Primary", ReplicatedUsing = OnRep_Mana)
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Mana)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Primary", ReplicatedUsing = OnRep_MaxMana)
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, MaxMana)

	// Regeneration
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Regeneration", ReplicatedUsing = OnRep_HealthRegen)
	FGameplayAttributeData HealthRegen;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, HealthRegen)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Regeneration", ReplicatedUsing = OnRep_ManaRegen)
	FGameplayAttributeData ManaRegen;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, ManaRegen)

	// Offensive Attributes
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_PhysicalDamage)
	FGameplayAttributeData PhysicalDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, PhysicalDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_EnergyDamage)
	FGameplayAttributeData EnergyDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, EnergyDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_AttackSpeed)
	FGameplayAttributeData AttackSpeed;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, AttackSpeed)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_CriticalChance)
	FGameplayAttributeData CriticalChance;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CriticalChance)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_CriticalDamage)
	FGameplayAttributeData CriticalDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CriticalDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_Lifesteal)
	FGameplayAttributeData Lifesteal;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Lifesteal)

	// Defensive Attributes
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_PhysicalArmor)
	FGameplayAttributeData PhysicalArmor;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, PhysicalArmor)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_EnergyArmor)
	FGameplayAttributeData EnergyArmor;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, EnergyArmor)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_PhysicalPenetration)
	FGameplayAttributeData PhysicalPenetration;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, PhysicalPenetration)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_EnergyPenetration)
	FGameplayAttributeData EnergyPenetration;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, EnergyPenetration)

	// Movement
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Movement", ReplicatedUsing = OnRep_MovementSpeed)
	FGameplayAttributeData MovementSpeed;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, MovementSpeed)

	// Cooldown Reduction
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Cooldown", ReplicatedUsing = OnRep_CooldownReduction)
	FGameplayAttributeData CooldownReduction;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CooldownReduction)

	// Meta Attributes (not replicated, used for damage calculations)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, IncomingDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingHealing;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, IncomingHealing)

protected:
	// Helper function to proportionally adjust current value when max value changes
	void AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, 
		const FGameplayAttributeData& MaxAttribute, float NewMaxValue, 
		const FGameplayAttribute& AffectedAttributeProperty) const;

public:
	// Replication callbacks
	UFUNCTION()
	virtual void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	virtual void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	virtual void OnRep_Mana(const FGameplayAttributeData& OldMana);

	UFUNCTION()
	virtual void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana);

	UFUNCTION()
	virtual void OnRep_HealthRegen(const FGameplayAttributeData& OldHealthRegen);

	UFUNCTION()
	virtual void OnRep_ManaRegen(const FGameplayAttributeData& OldManaRegen);

	UFUNCTION()
	virtual void OnRep_PhysicalDamage(const FGameplayAttributeData& OldPhysicalDamage);

	UFUNCTION()
	virtual void OnRep_EnergyDamage(const FGameplayAttributeData& OldEnergyDamage);

	UFUNCTION()
	virtual void OnRep_AttackSpeed(const FGameplayAttributeData& OldAttackSpeed);

	UFUNCTION()
	virtual void OnRep_CriticalChance(const FGameplayAttributeData& OldCriticalChance);

	UFUNCTION()
	virtual void OnRep_CriticalDamage(const FGameplayAttributeData& OldCriticalDamage);

	UFUNCTION()
	virtual void OnRep_Lifesteal(const FGameplayAttributeData& OldLifesteal);

	UFUNCTION()
	virtual void OnRep_PhysicalArmor(const FGameplayAttributeData& OldPhysicalArmor);

	UFUNCTION()
	virtual void OnRep_EnergyArmor(const FGameplayAttributeData& OldEnergyArmor);

	UFUNCTION()
	virtual void OnRep_PhysicalPenetration(const FGameplayAttributeData& OldPhysicalPenetration);

	UFUNCTION()
	virtual void OnRep_EnergyPenetration(const FGameplayAttributeData& OldEnergyPenetration);

	UFUNCTION()
	virtual void OnRep_MovementSpeed(const FGameplayAttributeData& OldMovementSpeed);

	UFUNCTION()
	virtual void OnRep_CooldownReduction(const FGameplayAttributeData& OldCooldownReduction);

	// Max Health changed callback
	void OnMaxHealthChanged(const FOnAttributeChangeData& Data);
};
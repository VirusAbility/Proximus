// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusHealthComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffectExtension.h"
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UProximusHealthComponent::UProximusHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	bIsAlive = true;
	AbilitySystemComponent = nullptr;
	AttributeSet = nullptr;
}

void UProximusHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// Get AbilitySystemComponent from owner
	AActor* Owner = GetOwner();
	if (Owner)
	{
		if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner))
		{
			UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
			if (ASC)
			{
				InitializeWithAbilitySystem(ASC);
			}
		}
	}
}

void UProximusHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UninitializeFromAbilitySystem();
	Super::EndPlay(EndPlayReason);
}

float UProximusHealthComponent::GetHealth() const
{
	return AttributeSet ? AttributeSet->GetHealth() : 0.0f;
}

float UProximusHealthComponent::GetMaxHealth() const
{
	return AttributeSet ? AttributeSet->GetMaxHealth() : 0.0f;
}

float UProximusHealthComponent::GetHealthPercent() const
{
	float MaxHP = GetMaxHealth();
	if (MaxHP > 0.0f)
	{
		return GetHealth() / MaxHP;
	}
	return 0.0f;
}

void UProximusHealthComponent::SetHealth(float NewHealth)
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return;
	}

	float MaxHP = GetMaxHealth();
	float ClampedHealth = FMath::Clamp(NewHealth, 0.0f, MaxHP);

	// Use GAS to set health
	AbilitySystemComponent->SetNumericAttributeBase(
		AttributeSet->GetHealthAttribute(),
		ClampedHealth
	);
}

void UProximusHealthComponent::ModifyHealth(float Delta, AActor* Instigator)
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return;
	}

	float CurrentHealth = GetHealth();
	float NewHealth = CurrentHealth + Delta;
	SetHealth(NewHealth);

	// Broadcast health changed
	OnHealthChanged.Broadcast(GetHealth(), GetMaxHealth(), Instigator);

	// Check for death
	if (bIsAlive && GetHealth() <= 0.0f)
	{
		HandleDeath(Instigator);
	}
}

void UProximusHealthComponent::Heal(float Amount, AActor* Instigator)
{
	if (Amount > 0.0f)
	{
		ModifyHealth(Amount, Instigator);
	}
}

void UProximusHealthComponent::Damage(float Amount, AActor* Instigator)
{
	if (Amount > 0.0f)
	{
		ModifyHealth(-Amount, Instigator);
	}
}

void UProximusHealthComponent::Kill(AActor* Instigator)
{
	if (!bIsAlive)
	{
		return;
	}

	SetHealth(0.0f);
	HandleDeath(Instigator);
}

void UProximusHealthComponent::Revive()
{
	if (bIsAlive)
	{
		return;
	}

	bIsAlive = true;

	// Restore full health
	SetHealth(GetMaxHealth());

	// Re-enable character
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->SetActorEnableCollision(true);
		Character->SetActorHiddenInGame(false);

		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
	}

	// Broadcast revive event
	OnRevive.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("[%s] Revived"), *GetOwner()->GetName());
}

void UProximusHealthComponent::HealthChanged(const FOnAttributeChangeData& Data)
{
	float NewHealth = Data.NewValue;
	float MaxHP = GetMaxHealth();

	// Get instigator from effect context
	AActor* Instigator = nullptr;
	if (Data.GEModData)
	{
		FGameplayEffectContextHandle ContextHandle = Data.GEModData->EffectSpec.GetEffectContext();
		Instigator = ContextHandle.GetInstigator();
	}

	// Broadcast health changed
	OnHealthChanged.Broadcast(NewHealth, MaxHP, Instigator);

	// Check for death
	if (bIsAlive && NewHealth <= 0.0f)
	{
		HandleDeath(Instigator);
	}
}

void UProximusHealthComponent::MaxHealthChanged(const FOnAttributeChangeData& Data)
{
	// Clamp current health to new max health
	float CurrentHealth = GetHealth();
	float NewMaxHealth = Data.NewValue;

	if (CurrentHealth > NewMaxHealth)
	{
		SetHealth(NewMaxHealth);
	}
}

void UProximusHealthComponent::InitializeWithAbilitySystem(UAbilitySystemComponent* ASC)
{
	if (!ASC)
	{
		return;
	}

	AbilitySystemComponent = ASC;
	AttributeSet = AbilitySystemComponent->GetSet<UProximusAttributeSet>();

	if (!AttributeSet)
	{
		UE_LOG(LogTemp, Error, TEXT("[%s] ProximusAttributeSet not found!"), *GetOwner()->GetName());
		return;
	}

	// Bind to health attribute changes
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		AttributeSet->GetHealthAttribute()).AddUObject(this, &UProximusHealthComponent::HealthChanged);

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		AttributeSet->GetMaxHealthAttribute()).AddUObject(this, &UProximusHealthComponent::MaxHealthChanged);

	// Initial health broadcast
	OnHealthChanged.Broadcast(GetHealth(), GetMaxHealth(), nullptr);

	UE_LOG(LogTemp, Log, TEXT("[%s] HealthComponent initialized with ASC"), *GetOwner()->GetName());
}

void UProximusHealthComponent::UninitializeFromAbilitySystem()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// Unbind delegates
	if (AttributeSet)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
			AttributeSet->GetHealthAttribute()).RemoveAll(this);

		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
			AttributeSet->GetMaxHealthAttribute()).RemoveAll(this);
	}

	AbilitySystemComponent = nullptr;
	AttributeSet = nullptr;
}

void UProximusHealthComponent::HandleDeath(AActor* Instigator)
{
	if (!bIsAlive)
	{
		return;
	}

	bIsAlive = false;

	// Broadcast death event
	OnDeath.Broadcast(Instigator);

	// Disable character
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->SetActorEnableCollision(false);
		
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->DisableMovement();
		}

		// Play death animation/effects (handled in blueprint or character class)
	}

	UE_LOG(LogTemp, Log, TEXT("[%s] Died. Killer: %s"), 
		*GetOwner()->GetName(), 
		Instigator ? *Instigator->GetName() : TEXT("None"));
}
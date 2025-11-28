// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusAbilitySystemComponent.h"
#include "Proximus/AbilitySystem/ProximusGameplayAbility.h"
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "AbilitySystemGlobals.h"

UProximusAbilitySystemComponent::UProximusAbilitySystemComponent()
{
}

void UProximusAbilitySystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	// Try to activate abilities with this input tag
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.Ability && AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			AbilitySpecInputPressed(AbilitySpec);

			if (!AbilitySpec.IsActive())
			{
				TryActivateAbility(AbilitySpec.Handle);
			}
		}
	}
}

void UProximusAbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.Ability && AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			AbilitySpecInputReleased(AbilitySpec);
		}
	}
}

void UProximusAbilitySystemComponent::AddCharacterAbilities(const TArray<TSubclassOf<UProximusGameplayAbility>>& StartupAbilities)
{
	if (GetOwnerRole() != ROLE_Authority || !AbilityActorInfo.IsValid() || AbilityActorInfo->AvatarActor == nullptr)
	{
		return;
	}

	for (TSubclassOf<UProximusGameplayAbility> AbilityClass : StartupAbilities)
	{
		if (!AbilityClass)
		{
			continue;
		}

		FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this);
		FGameplayAbilitySpecHandle Handle = GiveAbility(AbilitySpec);
		CharacterAbilityHandles.Add(Handle);
	}
}

void UProximusAbilitySystemComponent::RemoveCharacterAbilities(const TArray<TSubclassOf<UProximusGameplayAbility>>& AbilitiesToRemove)
{
	if (GetOwnerRole() != ROLE_Authority || !AbilityActorInfo.IsValid() || AbilityActorInfo->AvatarActor == nullptr)
	{
		return;
	}

	for (TSubclassOf<UProximusGameplayAbility> AbilityClass : AbilitiesToRemove)
	{
		if (!AbilityClass)
		{
			continue;
		}

		FGameplayAbilitySpecHandle HandleToRemove = FindAbilitySpecHandleForClass(AbilityClass);
		if (HandleToRemove.IsValid())
		{
			ClearAbility(HandleToRemove);
			CharacterAbilityHandles.Remove(HandleToRemove);
		}
	}
}

int32 UProximusAbilitySystemComponent::GetAbilityLevel(TSubclassOf<UProximusGameplayAbility> AbilityClass)
{
	FGameplayAbilitySpecHandle Handle = FindAbilitySpecHandleForClass(AbilityClass);
	if (Handle.IsValid())
	{
		FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(Handle);
		if (Spec)
		{
			return Spec->Level;
		}
	}

	return 0;
}

void UProximusAbilitySystemComponent::SetAbilityLevel(TSubclassOf<UProximusGameplayAbility> AbilityClass, int32 NewLevel)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	FGameplayAbilitySpecHandle Handle = FindAbilitySpecHandleForClass(AbilityClass);
	if (Handle.IsValid())
	{
		FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(Handle);
		if (Spec)
		{
			Spec->Level = NewLevel;
			MarkAbilitySpecDirty(*Spec);
		}
	}
}

void UProximusAbilitySystemComponent::ApplyEffectToSelf(TSubclassOf<UGameplayEffect> GameplayEffectClass, float Level)
{
	if (!GameplayEffectClass || !AbilityActorInfo.IsValid() || !AbilityActorInfo->AvatarActor.IsValid())
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = MakeEffectContext();
	EffectContext.AddSourceObject(AbilityActorInfo->AvatarActor.Get());

	FGameplayEffectSpecHandle NewHandle = MakeOutgoingSpec(GameplayEffectClass, Level, EffectContext);
	if (NewHandle.IsValid())
	{
		ApplyGameplayEffectSpecToSelf(*NewHandle.Data.Get());
	}
}

bool UProximusAbilitySystemComponent::IsAlive() const
{
	const UProximusAttributeSet* AttributeSetRef = GetSet<UProximusAttributeSet>();
	if (AttributeSetRef)
	{
		return AttributeSetRef->GetHealth() > 0.0f;
	}

	return false;
}

bool UProximusAbilitySystemComponent::HasMatchingGameplayTag(FGameplayTag TagToCheck) const
{
	return HasMatchingGameplayTag(TagToCheck);
}

bool UProximusAbilitySystemComponent::HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	return HasAllMatchingGameplayTags(TagContainer);
}

bool UProximusAbilitySystemComponent::HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	return HasAnyMatchingGameplayTags(TagContainer);
}

float UProximusAbilitySystemComponent::GetCooldownTimeRemaining(const FGameplayAbilitySpecHandle& AbilitySpecHandle) const
{
	FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(AbilitySpecHandle);
	if (!Spec)
	{
		return 0.0f;
	}

	const UGameplayAbility* Ability = Spec->Ability;
	if (!Ability)
	{
		return 0.0f;
	}

	const FGameplayTagContainer* CooldownTags = Ability->GetCooldownTags();
	if (!CooldownTags || CooldownTags->Num() == 0)
	{
		return 0.0f;
	}

	float TimeRemaining = 0.0f;
	for (const FGameplayTag& CooldownTag : *CooldownTags)
	{
		if (FGameplayTagContainer::EmptyContainer.HasTag(CooldownTag))
		{
			FGameplayEffectQuery Query;
			Query.OwningTagQuery = FGameplayTagQuery::MakeQuery_MatchAnyTags(FGameplayTagContainer(CooldownTag));

			TArray<float> Durations = GetActiveEffectsTimeRemaining(Query);
			if (Durations.Num() > 0)
			{
				Durations.Sort();
				TimeRemaining = Durations[Durations.Num() - 1];
			}
		}
	}

	return TimeRemaining;
}

float UProximusAbilitySystemComponent::GetCooldownTimeRemainingByTag(FGameplayTag CooldownTag) const
{
	if (!CooldownTag.IsValid())
	{
		return 0.0f;
	}

	FGameplayEffectQuery Query;
	Query.OwningTagQuery = FGameplayTagQuery::MakeQuery_MatchAnyTags(FGameplayTagContainer(CooldownTag));

	TArray<float> Durations = GetActiveEffectsTimeRemaining(Query);
	if (Durations.Num() > 0)
	{
		Durations.Sort();
		return Durations[Durations.Num() - 1];
	}

	return 0.0f;
}

void UProximusAbilitySystemComponent::RemoveActiveEffectsWithTags(const FGameplayTagContainer& Tags)
{
	FGameplayEffectQuery Query;
	Query.EffectTagQuery = FGameplayTagQuery::MakeQuery_MatchAnyTags(Tags);

	RemoveActiveEffects(Query);
}

void UProximusAbilitySystemComponent::RemoveActiveEffectsWithGrantedTags(const FGameplayTagContainer& Tags)
{
	FGameplayEffectQuery Query;
	Query.EffectTagQuery = FGameplayTagQuery::MakeQuery_MatchAnyTags(Tags);

	RemoveActiveEffects(Query);
}

FGameplayAbilitySpecHandle UProximusAbilitySystemComponent::FindAbilitySpecHandleForClass(TSubclassOf<UGameplayAbility> AbilityClass)
{
	for (const FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.Ability->GetClass() == AbilityClass)
		{
			return Spec.Handle;
		}
	}

	return FGameplayAbilitySpecHandle();
}
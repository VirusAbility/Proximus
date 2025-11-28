// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusCore.h"
#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"

// Custom Includes
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Components/ProximusHealthComponent.h"
#include "Proximus/Components/ProximusTeamComponent.h"
#include "Proximus/Character/ProximusHeroBase.h"
#include "Proximus/GameFramework/ProximusGameMode.h"

AProximusCore::AProximusCore()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(false);

	// Create Components
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UProximusAttributeSet>(TEXT("AttributeSet"));

	HealthComponent = CreateDefaultSubobject<UProximusHealthComponent>(TEXT("HealthComponent"));

	TeamComponent = CreateDefaultSubobject<UProximusTeamComponent>(TEXT("TeamComponent"));

	AoEDamageSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AoEDamageSphere"));
	AoEDamageSphere->SetupAttachment(RootComponent);
	AoEDamageSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	AoEDamageSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	AoEDamageSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// Default Values
	TeamId = 0;

	AoEDamageRadius = 1000.0f;
	AoEDamageInterval = 1.0f;
	AoEBaseDamage = 100.0f;

	bIsAlive = true;
	bIsVulnerable = false;
	LastAoEDamageTime = 0.0f;
}

void AProximusCore::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusCore, bIsAlive);
	DOREPLIFETIME(AProximusCore, bIsVulnerable);
}

void AProximusCore::BeginPlay()
{
	Super::BeginPlay();

	// Setup AoE Damage Sphere
	AoEDamageSphere->SetSphereRadius(AoEDamageRadius);
	AoEDamageSphere->OnComponentBeginOverlap.AddDynamic(this, &AProximusCore::OnAoESphereBeginOverlap);
	AoEDamageSphere->OnComponentEndOverlap.AddDynamic(this, &AProximusCore::OnAoESphereEndOverlap);

	// Setup Team Component
	if (TeamComponent)
	{
		TeamComponent->SetTeamId(TeamId);
	}

	// Initialize GAS
	if (HasAuthority())
	{
		InitializeAttributes();
		InitializeAbilities();
	}

	// Bind Health Events
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &AProximusCore::OnHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &AProximusCore::OnDeath);
	}
}

void AProximusCore::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority() || !bIsAlive)
	{
		return;
	}

	UpdateAoEDamage(DeltaTime);
}

UAbilitySystemComponent* AProximusCore::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

int32 AProximusCore::GetTeamId() const
{
	return TeamComponent ? TeamComponent->GetTeamId() : -1;
}

void AProximusCore::SetVulnerable(bool bVulnerable)
{
	if (!HasAuthority())
	{
		return;
	}

	bIsVulnerable = bVulnerable;

	// Apply or remove invulnerability effect
	if (AbilitySystemComponent && CoreInvulnerabilityEffect)
	{
		if (!bIsVulnerable)
		{
			FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
			EffectContext.AddSourceObject(this);

			FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
				CoreInvulnerabilityEffect, 1.0f, EffectContext);

			if (SpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
		else
		{
			// Remove invulnerability
			FGameplayTagContainer TagContainer;
			TagContainer.AddTag(FGameplayTag::RequestGameplayTag(FName("Effect.Invulnerable")));
			AbilitySystemComponent->RemoveActiveEffectsWithTags(TagContainer);
		}
	}
}

void AProximusCore::DestroyCore(AActor* Destroyer)
{
	if (!HasAuthority() || !bIsAlive)
	{
		return;
	}

	bIsAlive = false;

	// Determine winning team
	int32 WinningTeamId = -1;
	if (UProximusTeamComponent* DestroyerTeam = Destroyer->FindComponentByClass<UProximusTeamComponent>())
	{
		WinningTeamId = DestroyerTeam->GetTeamId();
	}

	// Broadcast event
	OnCoreDestroyed.Broadcast(this, WinningTeamId);

	// Notify GameMode
	if (AProximusGameMode* GameMode = Cast<AProximusGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GameMode->OnCoreDestroyed(this, WinningTeamId);
	}

	// Play effects
	MulticastPlayDestructionEffects();

	// Disable collision
	SetActorEnableCollision(false);

	// Hide core
	SetActorHiddenInGame(true);
}

void AProximusCore::InitializeAttributes()
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return;
	}

	float MaxHealth = 10000.0f;

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetMaxHealthAttribute())
		.AddUObject(AttributeSet, &UProximusAttributeSet::OnMaxHealthChanged);

	AttributeSet->SetMaxHealth(MaxHealth);
	AttributeSet->SetHealth(MaxHealth);
}

void AProximusCore::InitializeAbilities()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// Apply invulnerability if not vulnerable
	if (!bIsVulnerable)
	{
		SetVulnerable(false);
	}
}

void AProximusCore::UpdateAoEDamage(float DeltaTime)
{
	float CurrentTime = GetWorld()->GetTimeSeconds();
	float TimeSinceLastDamage = CurrentTime - LastAoEDamageTime;

	if (TimeSinceLastDamage >= AoEDamageInterval)
	{
		ApplyAoEDamage();
		LastAoEDamageTime = CurrentTime;
	}
}

void AProximusCore::ApplyAoEDamage()
{
	if (EnemiesInRange.Num() == 0 || !AbilitySystemComponent || !CoreAoEDamageEffect)
	{
		return;
	}

	for (AActor* Enemy : EnemiesInRange)
	{
		if (!Enemy || !Enemy->IsValidLowLevel())
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Enemy);
		if (!TargetASC)
		{
			continue;
		}

		FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
		EffectContext.AddSourceObject(this);
		EffectContext.AddInstigator(this, this);

		FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
			CoreAoEDamageEffect, 1.0f, EffectContext);

		if (SpecHandle.IsValid())
		{
			SpecHandle.Data.Get()->SetSetByCallerMagnitude(
				FGameplayTag::RequestGameplayTag(FName("Data.Damage")), AoEBaseDamage);

			AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		}
	}

	MulticastPlayAoEDamageEffects();
}

void AProximusCore::DetectEnemiesInRange()
{
	// Handled by overlap events
}

void AProximusCore::OnAoESphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	// Check if enemy hero
	if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(OtherActor))
	{
		if (UProximusTeamComponent* HeroTeam = Hero->GetTeamComponent())
		{
			if (TeamComponent && !TeamComponent->IsSameTeam(HeroTeam))
			{
				EnemiesInRange.AddUnique(OtherActor);
			}
		}
	}
}

void AProximusCore::OnAoESphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	EnemiesInRange.Remove(OtherActor);
}

void AProximusCore::OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator)
{
	// Handle health changed events
}

void AProximusCore::OnDeath(AActor* Instigator)
{
	if (!HasAuthority())
	{
		return;
	}

	DestroyCore(Instigator);
}

void AProximusCore::MulticastPlayDestructionEffects_Implementation()
{
	// Play destruction VFX and SFX
}

void AProximusCore::MulticastPlayAoEDamageEffects_Implementation()
{
	// Play AoE damage VFX and SFX
}

void AProximusCore::OnRep_IsAlive()
{
	if (!bIsAlive)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
}
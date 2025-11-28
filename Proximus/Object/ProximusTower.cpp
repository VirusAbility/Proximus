// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusTower.h"
#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"

// Custom Includes
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Components/ProximusHealthComponent.h"
#include "Proximus/Components/ProximusTeamComponent.h"
#include "Proximus/Character/ProximusHeroBase.h"
#include "ProximusMinion.h"
#include "Proximus/Player/ProximusPlayerState.h"

AProximusTower::AProximusTower()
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

	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
	DetectionSphere->SetupAttachment(RootComponent);
	DetectionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	AttackRangeSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AttackRangeSphere"));
	AttackRangeSphere->SetupAttachment(RootComponent);
	AttackRangeSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Default Values
	TowerType = ETowerType::T1_Outer;
	TowerLane = ETowerLane::Middle;
	TeamId = 0;

	AttackRange = 1200.0f;
	DetectionRange = 1500.0f;
	AttackRate = 1.0f;
	BaseDamage = 150.0f;
	DamageScalingPerHit = 25.0f;
	MaxDamageStacks = 5;

	GoldReward = 200;
	ExperienceReward = 100;
	ExperienceShareRadius = 1500.0f;

	bIsAlive = true;
	bIsInvulnerable = false;
	CurrentTarget = nullptr;
	LastAttackTime = 0.0f;
	CurrentDamageStacks = 0;
	LastHitTarget = nullptr;
}

void AProximusTower::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusTower, bIsAlive);
	DOREPLIFETIME(AProximusTower, bIsInvulnerable);
	DOREPLIFETIME(AProximusTower, CurrentTarget);
}

void AProximusTower::BeginPlay()
{
	Super::BeginPlay();

	// Setup Detection Sphere
	DetectionSphere->SetSphereRadius(DetectionRange);
	DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &AProximusTower::OnDetectionSphereBeginOverlap);
	DetectionSphere->OnComponentEndOverlap.AddDynamic(this, &AProximusTower::OnDetectionSphereEndOverlap);

	AttackRangeSphere->SetSphereRadius(AttackRange);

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
		HealthComponent->OnHealthChanged.AddDynamic(this, &AProximusTower::OnHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &AProximusTower::OnDeath);
	}
}

void AProximusTower::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority() || !bIsAlive)
	{
		return;
	}

	UpdateTargeting();

	if (CurrentTarget && CanAttack())
	{
		PerformAttack();
	}
}

UAbilitySystemComponent* AProximusTower::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

int32 AProximusTower::GetTeamId() const
{
	return TeamComponent ? TeamComponent->GetTeamId() : -1;
}

void AProximusTower::InitializeAttributes()
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return;
	}

	// Set initial attribute values based on tower type
	float MaxHealth = 3000.0f;
	float MaxMana = 0.0f;
	float PhysicalDamage = BaseDamage;
	float Armor = 50.0f;

	switch (TowerType)
	{
	case ETowerType::T1_Outer:
		MaxHealth = 2500.0f;
		PhysicalDamage = 150.0f;
		break;
	case ETowerType::T2_Inner:
		MaxHealth = 3500.0f;
		PhysicalDamage = 200.0f;
		break;
	case ETowerType::Inhibitor:
		MaxHealth = 5000.0f;
		PhysicalDamage = 250.0f;
		break;
	}

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetMaxHealthAttribute())
		.AddUObject(AttributeSet, &UProximusAttributeSet::OnMaxHealthChanged);

	AttributeSet->SetMaxHealth(MaxHealth);
	AttributeSet->SetHealth(MaxHealth);
	AttributeSet->SetMaxMana(MaxMana);
	AttributeSet->SetMana(MaxMana);
	AttributeSet->SetPhysicalDamage(PhysicalDamage);
	AttributeSet->SetPhysicalArmor(Armor);
	AttributeSet->SetEnergyArmor(Armor);
}

void AProximusTower::InitializeAbilities()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// Apply invulnerability effect if needed
	if (bIsInvulnerable && TowerInvulnerabilityEffect)
	{
		FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
		EffectContext.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
			TowerInvulnerabilityEffect, 1.0f, EffectContext);

		if (SpecHandle.IsValid())
		{
			AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
}

void AProximusTower::UpdateTargeting()
{
	if (!bIsAlive)
	{
		if (CurrentTarget)
		{
			AActor* OldTarget = CurrentTarget;
			CurrentTarget = nullptr;
			OnTowerTargetChanged.Broadcast(OldTarget, nullptr);
		}
		return;
	}

	// Remove invalid targets
	DetectedEnemies.RemoveAll([this](AActor* Enemy)
	{
		return !IsValidTarget(Enemy);
	});

	AActor* BestTarget = FindBestTarget();

	if (BestTarget != CurrentTarget)
	{
		AActor* OldTarget = CurrentTarget;
		CurrentTarget = BestTarget;
		OnTowerTargetChanged.Broadcast(OldTarget, CurrentTarget);

		// Reset damage stacks if target changed
		if (CurrentTarget != LastHitTarget)
		{
			CurrentDamageStacks = 0;
		}
	}
}

AActor* AProximusTower::FindBestTarget()
{
	if (DetectedEnemies.Num() == 0)
	{
		return nullptr;
	}

	AActor* BestTarget = nullptr;
	float BestPriority = -1.0f;

	for (AActor* Enemy : DetectedEnemies)
	{
		if (!IsInAttackRange(Enemy))
		{
			continue;
		}

		float Priority = GetTargetPriority(Enemy);
		if (Priority > BestPriority)
		{
			BestPriority = Priority;
			BestTarget = Enemy;
		}
	}

	return BestTarget;
}

bool AProximusTower::IsValidTarget(AActor* Target) const
{
	if (!Target || !Target->IsValidLowLevel() || Target->IsPendingKillPending())
	{
		return false;
	}

	// Check if alive
	if (UProximusHealthComponent* TargetHealth = Target->FindComponentByClass<UProximusHealthComponent>())
	{
		if (!TargetHealth->IsAlive())
		{
			return false;
		}
	}

	// Check team
	if (UProximusTeamComponent* TargetTeam = Target->FindComponentByClass<UProximusTeamComponent>())
	{
		if (TeamComponent && TeamComponent->IsSameTeam(TargetTeam))
		{
			return false;
		}
	}

	return true;
}

float AProximusTower::GetTargetPriority(AActor* Target) const
{
	if (!Target)
	{
		return 0.0f;
	}

	float Priority = 0.0f;

	// Priority 1: Heroes attacking allied heroes (highest)
	if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Target))
	{
		Priority += 1000.0f;
		// TODO: Check if hero recently attacked allied hero
	}

	// Priority 2: Any hero in range
	if (Target->IsA(AProximusHeroBase::StaticClass()))
	{
		Priority += 500.0f;
	}

	// Priority 3: Minions (closest first)
	if (Target->IsA(AProximusMinion::StaticClass()))
	{
		float Distance = GetDistanceToTarget(Target);
		Priority += (AttackRange - Distance); // Closer = higher priority
	}

	return Priority;
}

void AProximusTower::PerformAttack()
{
	if (!CurrentTarget || !CanAttack())
	{
		return;
	}

	LastAttackTime = GetWorld()->GetTimeSeconds();

	// Increase damage stacks if same target
	if (CurrentTarget == LastHitTarget && CurrentTarget->IsA(AProximusHeroBase::StaticClass()))
	{
		CurrentDamageStacks = FMath::Min(CurrentDamageStacks + 1, MaxDamageStacks);
	}
	else
	{
		CurrentDamageStacks = 0;
	}

	LastHitTarget = CurrentTarget;

	ApplyDamageToTarget(CurrentTarget);
	MulticastPlayAttackEffects(CurrentTarget);
}

void AProximusTower::ApplyDamageToTarget(AActor* Target)
{
	if (!Target || !AbilitySystemComponent || !TowerDamageEffect)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
	if (!TargetASC)
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	EffectContext.AddInstigator(this, this);

	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
		TowerDamageEffect, 1.0f, EffectContext);

	if (SpecHandle.IsValid())
	{
		// Calculate damage with stacks
		float TotalDamage = BaseDamage + (CurrentDamageStacks * DamageScalingPerHit);
		SpecHandle.Data.Get()->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Damage")), TotalDamage);

		AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	}
}

void AProximusTower::OnDetectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || !IsValidTarget(OtherActor))
	{
		return;
	}

	DetectedEnemies.AddUnique(OtherActor);
}

void AProximusTower::OnDetectionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	DetectedEnemies.Remove(OtherActor);
}

void AProximusTower::OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator)
{
	// Handle health changed events
	// Can be used for VFX, UI updates, etc.
}

void AProximusTower::OnDeath(AActor* Instigator)
{
	if (!HasAuthority())
	{
		return;
	}

	DestroyTower(Instigator);
}

void AProximusTower::DestroyTower(AActor* Destroyer)
{
	if (!HasAuthority() || !bIsAlive)
	{
		return;
	}

	bIsAlive = false;
	CurrentTarget = nullptr;
	DetectedEnemies.Empty();

	// Distribute rewards
	DistributeRewards(Destroyer);

	// Broadcast event
	OnTowerDestroyed.Broadcast(this);

	// Play effects
	MulticastPlayDestructionEffects();

	// Disable collision
	SetActorEnableCollision(false);

	// Hide tower (or play destruction animation)
	SetActorHiddenInGame(true);
}

void AProximusTower::DistributeRewards(AActor* Destroyer)
{
	GiveGoldReward(Destroyer);
	GiveExperienceReward(Destroyer);
}

void AProximusTower::GiveGoldReward(AActor* Destroyer)
{
	if (!Destroyer)
	{
		return;
	}

	// Give gold to destroyer
	if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Destroyer))
	{
		if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
		{
			PS->AddGold(GoldReward);
		}
	}

	// Give shared gold to team
	int32 SharedGold = GoldReward / 2; // 50% split among team
	TArray<AActor*> AllHeroes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusHeroBase::StaticClass(), AllHeroes);

	for (AActor* Actor : AllHeroes)
	{
		if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor))
		{
			if (Hero != Destroyer && TeamComponent && TeamComponent->IsSameTeam(Hero->GetTeamComponent()))
			{
				if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
				{
					PS->AddGold(SharedGold);
				}
			}
		}
	}
}

void AProximusTower::GiveExperienceReward(AActor* Destroyer)
{
	if (!Destroyer)
	{
		return;
	}

	TArray<AActor*> AllHeroes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusHeroBase::StaticClass(), AllHeroes);

	for (AActor* Actor : AllHeroes)
	{
		if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor))
		{
			// Check team and distance
			if (TeamComponent && TeamComponent->IsSameTeam(Hero->GetTeamComponent()))
			{
				continue;
			}

			float Distance = GetDistanceToTarget(Hero);
			if (Distance <= ExperienceShareRadius)
			{
				// Give experience based on distance (closer = more XP)
				float XPMultiplier = 1.0f - (Distance / ExperienceShareRadius) * 0.5f;
				int32 XPToGive = FMath::RoundToInt(ExperienceReward * XPMultiplier);

				if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
				{
					PS->AddExperience(XPToGive);
				}
			}
		}
	}
}

void AProximusTower::MulticastPlayDestructionEffects_Implementation()
{
	// Play destruction VFX and SFX
	// TODO: Implement with Niagara particles and sound cues
}

void AProximusTower::MulticastPlayAttackEffects_Implementation(AActor* Target)
{
	// Play attack VFX and SFX
	// TODO: Implement projectile spawning and effects
}

void AProximusTower::OnRep_IsAlive()
{
	if (!bIsAlive)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
}

void AProximusTower::OnRep_CurrentTarget(AActor* OldTarget)
{
	OnTowerTargetChanged.Broadcast(OldTarget, CurrentTarget);
}

bool AProximusTower::CanAttack() const
{
	if (!bIsAlive || bIsInvulnerable || !CurrentTarget)
	{
		return false;
	}

	float TimeSinceLastAttack = GetWorld()->GetTimeSeconds() - LastAttackTime;
	return TimeSinceLastAttack >= AttackRate;
}

bool AProximusTower::IsInAttackRange(AActor* Target) const
{
	return GetDistanceToTarget(Target) <= AttackRange;
}

float AProximusTower::GetDistanceToTarget(AActor* Target) const
{
	if (!Target)
	{
		return FLT_MAX;
	}

	return FVector::Dist(GetActorLocation(), Target->GetActorLocation());
}
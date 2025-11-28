// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusMinion.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "AIController.h"

// Custom Includes
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Components/ProximusHealthComponent.h"
#include "Proximus/Components/ProximusTeamComponent.h"
#include "Proximus/Character/ProximusHeroBase.h"
#include "ProximusTower.h"
#include "Proximus/Player/ProximusPlayerState.h"

AProximusMinion::AProximusMinion()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// Create Components
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UProximusAttributeSet>(TEXT("AttributeSet"));

	HealthComponent = CreateDefaultSubobject<UProximusHealthComponent>(TEXT("HealthComponent"));

	TeamComponent = CreateDefaultSubobject<UProximusTeamComponent>(TEXT("TeamComponent"));

	PerceptionStimuliSource = CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("PerceptionStimuliSource"));

	// Character Movement
	GetCharacterMovement()->MaxWalkSpeed = 325.0f;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	// Default Values
	MinionType = EMinionType::Melee;
	MinionLane = EMinionLane::Middle;
	TeamId = 0;

	AttackRange = 150.0f;
	DetectionRange = 800.0f;
	AttackRate = 1.0f;
	BaseDamage = 20.0f;

	MovementSpeed = 325.0f;
	WaypointReachThreshold = 100.0f;

	GoldReward = 15;
	ExperienceReward = 30;
	ExperienceShareRadius = 1200.0f;

	CurrentAIState = EMinionAIState::Advancing;
	CurrentTarget = nullptr;
	CurrentWaypointIndex = 0;
	LastAttackTime = 0.0f;
}

void AProximusMinion::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusMinion, CurrentAIState);
	DOREPLIFETIME(AProximusMinion, CurrentTarget);
	DOREPLIFETIME(AProximusMinion, Waypoints);
	DOREPLIFETIME(AProximusMinion, CurrentWaypointIndex);
}

void AProximusMinion::BeginPlay()
{
	Super::BeginPlay();

	// Setup AI Perception
	SetupAIPerception();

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
		HealthComponent->OnHealthChanged.AddDynamic(this, &AProximusMinion::OnHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &AProximusMinion::OnDeath);
	}

	// Set movement speed
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;
	}
}

void AProximusMinion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority() || !IsAlive())
	{
		return;
	}

	UpdateAI(DeltaTime);
}

void AProximusMinion::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

UAbilitySystemComponent* AProximusMinion::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

int32 AProximusMinion::GetTeamId() const
{
	return TeamComponent ? TeamComponent->GetTeamId() : -1;
}

bool AProximusMinion::IsAlive() const
{
	return HealthComponent && HealthComponent->IsAlive();
}

void AProximusMinion::SetWaypoints(const TArray<FVector>& NewWaypoints)
{
	Waypoints = NewWaypoints;
	CurrentWaypointIndex = 0;
}

FVector AProximusMinion::GetCurrentWaypoint() const
{
	if (Waypoints.IsValidIndex(CurrentWaypointIndex))
	{
		return Waypoints[CurrentWaypointIndex];
	}
	return GetActorLocation();
}

void AProximusMinion::InitializeAttributes()
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return;
	}

	// Set attributes based on minion type
	float MaxHealth = 500.0f;
	float AttackPower = BaseDamage;
	float Armor = 10.0f;
	float AttackSpeed = 1.0f;

	switch (MinionType)
	{
	case EMinionType::Melee:
		MaxHealth = 500.0f;
		AttackPower = 20.0f;
		AttackRange = 150.0f;
		break;
	case EMinionType::Ranged:
		MaxHealth = 350.0f;
		AttackPower = 15.0f;
		AttackRange = 600.0f;
		break;
	case EMinionType::Siege:
		MaxHealth = 800.0f;
		AttackPower = 50.0f;
		AttackRange = 300.0f;
		break;
	case EMinionType::Super:
		MaxHealth = 1500.0f;
		AttackPower = 100.0f;
		AttackRange = 150.0f;
		Armor = 50.0f;
		break;
	}

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetMaxHealthAttribute())
		.AddUObject(AttributeSet, &UProximusAttributeSet::OnMaxHealthChanged);

	AttributeSet->SetMaxHealth(MaxHealth);
	AttributeSet->SetHealth(MaxHealth);
	AttributeSet->SetAttackPower(AttackPower);
	AttributeSet->SetArmor(Armor);
	AttributeSet->SetAttackSpeed(AttackSpeed);
}

void AProximusMinion::InitializeAbilities()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// Apply passive effects
	for (TSubclassOf<UGameplayEffect> PassiveEffect : PassiveEffects)
	{
		if (PassiveEffect)
		{
			FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
			EffectContext.AddSourceObject(this);

			FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
				PassiveEffect, 1.0f, EffectContext);

			if (SpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
	}
}

void AProximusMinion::SetupAIPerception()
{
	if (PerceptionStimuliSource)
	{
		PerceptionStimuliSource->RegisterForSense(UAISense_Sight::StaticClass());
		PerceptionStimuliSource->RegisterWithPerceptionSystem();
	}
}

void AProximusMinion::UpdateAI(float DeltaTime)
{
	switch (CurrentAIState)
	{
	case EMinionAIState::Advancing:
		DetectNearbyEnemies();
		if (DetectedEnemies.Num() > 0)
		{
			ChangeAIState(EMinionAIState::Fighting);
		}
		else
		{
			UpdateMovement(DeltaTime);
		}
		break;

	case EMinionAIState::Fighting:
		UpdateCombat(DeltaTime);
		break;

	case EMinionAIState::AttackingTower:
		UpdateCombat(DeltaTime);
		break;

	case EMinionAIState::Dead:
		// Do nothing
		break;
	}
}

void AProximusMinion::UpdateMovement(float DeltaTime)
{
	if (Waypoints.Num() == 0)
	{
		return;
	}

	if (HasReachedWaypoint())
	{
		AdvanceToNextWaypoint();
	}
	else
	{
		MoveTowardsWaypoint(DeltaTime);
	}
}

void AProximusMinion::UpdateCombat(float DeltaTime)
{
	UpdateTargeting();

	if (!CurrentTarget)
	{
		// No target, return to advancing
		ChangeAIState(EMinionAIState::Advancing);
		return;
	}

	// Move towards target if out of range
	if (!IsInAttackRange(CurrentTarget))
	{
		FVector Direction = (CurrentTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		AddMovementInput(Direction, 1.0f);
	}
	else
	{
		// Attack if in range
		if (CanAttack())
		{
			PerformAttack();
		}
	}
}

void AProximusMinion::ChangeAIState(EMinionAIState NewState)
{
	if (CurrentAIState == NewState)
	{
		return;
	}

	EMinionAIState OldState = CurrentAIState;
	CurrentAIState = NewState;

	// State-specific logic
	switch (NewState)
	{
	case EMinionAIState::Advancing:
		CurrentTarget = nullptr;
		break;

	case EMinionAIState::Fighting:
		// Stop movement when fighting
		break;

	case EMinionAIState::AttackingTower:
		// Focus on tower
		break;

	case EMinionAIState::Dead:
		// Disable collision and AI
		SetActorEnableCollision(false);
		GetCharacterMovement()->DisableMovement();
		break;
	}
}

void AProximusMinion::AdvanceToNextWaypoint()
{
	CurrentWaypointIndex++;

	if (CurrentWaypointIndex >= Waypoints.Num())
	{
		// Reached end of waypoints, loop back or stop
		CurrentWaypointIndex = Waypoints.Num() - 1;
	}
}

bool AProximusMinion::HasReachedWaypoint() const
{
	return GetDistanceToWaypoint() <= WaypointReachThreshold;
}

void AProximusMinion::MoveTowardsWaypoint(float DeltaTime)
{
	FVector CurrentWaypoint = GetCurrentWaypoint();
	FVector Direction = (CurrentWaypoint - GetActorLocation()).GetSafeNormal();
	
	AddMovementInput(Direction, 1.0f);
}

void AProximusMinion::UpdateTargeting()
{
	DetectNearbyEnemies();
	
	AActor* BestTarget = FindBestTarget();

	if (BestTarget != CurrentTarget)
	{
		CurrentTarget = BestTarget;
	}
}

AActor* AProximusMinion::FindBestTarget()
{
	if (DetectedEnemies.Num() == 0)
	{
		return nullptr;
	}

	AActor* BestTarget = nullptr;
	float BestPriority = -1.0f;

	for (AActor* Enemy : DetectedEnemies)
	{
		if (!IsValidTarget(Enemy))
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

bool AProximusMinion::IsValidTarget(AActor* Target) const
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
	if (!IsEnemyTeam(Target))
	{
		return false;
	}

	return true;
}

float AProximusMinion::GetTargetPriority(AActor* Target) const
{
	if (!Target)
	{
		return 0.0f;
	}

	float Priority = 0.0f;
	float Distance = GetDistanceToTarget(Target);

	// Priority 1: Enemy minions (closest)
	if (Target->IsA(AProximusMinion::StaticClass()))
	{
		Priority = 1000.0f - Distance;
	}

	// Priority 2: Towers (if no minions)
	if (Target->IsA(AProximusTower::StaticClass()))
	{
		Priority = 500.0f - Distance;
	}

	// Priority 3: Heroes (if attacking us)
	if (Target->IsA(AProximusHeroBase::StaticClass()))
	{
		Priority = 2000.0f - Distance;
	}

	return Priority;
}

void AProximusMinion::DetectNearbyEnemies()
{
	DetectedEnemies.Empty();

	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors);

	for (AActor* Actor : OverlappingActors)
	{
		float Distance = GetDistanceToTarget(Actor);
		if (Distance <= DetectionRange && IsEnemyTeam(Actor))
		{
			if (Actor->IsA(AProximusMinion::StaticClass()) || 
				Actor->IsA(AProximusTower::StaticClass()) ||
				Actor->IsA(AProximusHeroBase::StaticClass()))
			{
				DetectedEnemies.AddUnique(Actor);
			}
		}
	}
}

void AProximusMinion::PerformAttack()
{
	if (!CurrentTarget || !CanAttack())
	{
		return;
	}

	LastAttackTime = GetWorld()->GetTimeSeconds();

	ApplyDamageToTarget(CurrentTarget);
	MulticastPlayAttackEffects(CurrentTarget);
}

void AProximusMinion::ApplyDamageToTarget(AActor* Target)
{
	if (!Target || !AbilitySystemComponent || !MinionDamageEffect)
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
		MinionDamageEffect, 1.0f, EffectContext);

	if (SpecHandle.IsValid())
	{
		SpecHandle.Data.Get()->SetSetByCallerMagnitude(
			FGameplayTag::RequestGameplayTag(FName("Data.Damage")), BaseDamage);

		AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	}
}

bool AProximusMinion::CanAttack() const
{
	if (!IsAlive() || !CurrentTarget)
	{
		return false;
	}

	float TimeSinceLastAttack = GetWorld()->GetTimeSeconds() - LastAttackTime;
	return TimeSinceLastAttack >= AttackRate;
}

bool AProximusMinion::IsInAttackRange(AActor* Target) const
{
	return GetDistanceToTarget(Target) <= AttackRange;
}

void AProximusMinion::OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator)
{
	// Handle health changed events
}

void AProximusMinion::OnDeath(AActor* Instigator)
{
	if (!HasAuthority())
	{
		return;
	}

	ChangeAIState(EMinionAIState::Dead);

	// Distribute rewards
	DistributeRewards(Instigator);

	// Broadcast event
	OnMinionDeath.Broadcast(this, Instigator);

	// Play effects
	MulticastPlayDeathEffects();

	// Destroy after delay
	FTimerHandle DestroyTimer;
	GetWorldTimerManager().SetTimer(DestroyTimer, [this]()
	{
		Destroy();
	}, 5.0f, false);
}

void AProximusMinion::DistributeRewards(AActor* Killer)
{
	GiveGoldReward(Killer);
	GiveExperienceReward(Killer);
}

void AProximusMinion::GiveGoldReward(AActor* Killer)
{
	if (!Killer)
	{
		return;
	}

	// Give gold only to last hitter
	if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Killer))
	{
		if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
		{
			PS->AddGold(GoldReward);
		}
	}
}

void AProximusMinion::GiveExperienceReward(AActor* Killer)
{
	TArray<AActor*> AllHeroes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusHeroBase::StaticClass(), AllHeroes);

	for (AActor* Actor : AllHeroes)
	{
		if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor))
		{
			// Check team
			if (IsEnemyTeam(Hero))
			{
				float Distance = GetDistanceToTarget(Hero);
				if (Distance <= ExperienceShareRadius)
				{
					if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
					{
						PS->AddExperience(ExperienceReward);
					}
				}
			}
		}
	}
}

void AProximusMinion::MulticastPlayDeathEffects_Implementation()
{
	// Play death VFX and SFX
}

void AProximusMinion::MulticastPlayAttackEffects_Implementation(AActor* Target)
{
	// Play attack VFX and SFX
}

void AProximusMinion::OnRep_CurrentAIState(EMinionAIState OldState)
{
	// Handle state change on clients
}

void AProximusMinion::OnRep_CurrentTarget(AActor* OldTarget)
{
	// Handle target change on clients
}

float AProximusMinion::GetDistanceToTarget(AActor* Target) const
{
	if (!Target)
	{
		return FLT_MAX;
	}

	return FVector::Dist(GetActorLocation(), Target->GetActorLocation());
}

float AProximusMinion::GetDistanceToWaypoint() const
{
	FVector CurrentWaypoint = GetCurrentWaypoint();
	return FVector::Dist(GetActorLocation(), CurrentWaypoint);
}

bool AProximusMinion::IsEnemyTeam(AActor* Target) const
{
	if (!Target || !TeamComponent)
	{
		return false;
	}

	UProximusTeamComponent* TargetTeam = Target->FindComponentByClass<UProximusTeamComponent>();
	if (!TargetTeam)
	{
		return false;
	}

	return !TeamComponent->IsSameTeam(TargetTeam);
}
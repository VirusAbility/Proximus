// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "ProximusMinion.generated.h"

class UAbilitySystemComponent;
class UProximusAttributeSet;
class UProximusHealthComponent;
class UProximusTeamComponent;
class UAIPerceptionStimuliSourceComponent;
class UGameplayEffect;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMinionDeathSignature, AProximusMinion*, Minion, AActor*, Killer);

/**
 * 미니언 타입
 */
UENUM(BlueprintType)
enum class EMinionType : uint8
{
	Melee			UMETA(DisplayName = "Melee Minion"),
	Ranged			UMETA(DisplayName = "Ranged Minion"),
	Siege			UMETA(DisplayName = "Siege Minion"),
	Super			UMETA(DisplayName = "Super Minion")
};

/**
 * 미니언 레인
 */
UENUM(BlueprintType)
enum class EMinionLane : uint8
{
	Left			UMETA(DisplayName = "Left Lane"),
	Middle			UMETA(DisplayName = "Middle Lane"),
	Right			UMETA(DisplayName = "Right Lane")
};

/**
 * 미니언 AI 상태
 */
UENUM(BlueprintType)
enum class EMinionAIState : uint8
{
	Advancing		UMETA(DisplayName = "Advancing"),
	Fighting		UMETA(DisplayName = "Fighting"),
	AttackingTower	UMETA(DisplayName = "Attacking Tower"),
	Dead			UMETA(DisplayName = "Dead")
};

/**
 * Paragon 스타일 MOBA 미니언
 * - 자동 레인 이동
 * - 자동 전투 (미니언, 타워, 영웅)
 * - 마지막 타격 골드 지급
 * - 경험치 공유
 */
UCLASS()
class PROXIMUS_API AProximusMinion : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AProximusMinion();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void PossessedBy(AController* NewController) override;

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// 미니언 정보
	UFUNCTION(BlueprintCallable, Category = "Minion")
	EMinionType GetMinionType() const { return MinionType; }

	UFUNCTION(BlueprintCallable, Category = "Minion")
	EMinionLane GetMinionLane() const { return MinionLane; }

	UFUNCTION(BlueprintCallable, Category = "Minion")
	int32 GetTeamId() const;

	// 미니언 상태
	UFUNCTION(BlueprintCallable, Category = "Minion")
	EMinionAIState GetAIState() const { return CurrentAIState; }

	UFUNCTION(BlueprintCallable, Category = "Minion")
	AActor* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintCallable, Category = "Minion")
	bool IsAlive() const;

	// 웨이포인트 시스템
	UFUNCTION(BlueprintCallable, Category = "Minion|Navigation")
	void SetWaypoints(const TArray<FVector>& NewWaypoints);

	UFUNCTION(BlueprintCallable, Category = "Minion|Navigation")
	FVector GetCurrentWaypoint() const;

protected:
	// 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UProximusAttributeSet* AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UProximusHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UProximusTeamComponent* TeamComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAIPerceptionStimuliSourceComponent* PerceptionStimuliSource;

	// 미니언 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Config")
	EMinionType MinionType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Config")
	EMinionLane MinionLane;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Config")
	int32 TeamId;

	// 전투 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Combat")
	float AttackRange;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Combat")
	float DetectionRange;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Combat")
	float AttackRate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Combat")
	float BaseDamage;

	// 이동 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Movement")
	float MovementSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Movement")
	float WaypointReachThreshold;

	// 보상 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Rewards")
	int32 GoldReward;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Rewards")
	int32 ExperienceReward;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion|Rewards")
	float ExperienceShareRadius;

	// Gameplay Effects
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Abilities")
	TSubclassOf<UGameplayEffect> MinionDamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Abilities")
	TArray<TSubclassOf<UGameplayEffect>> PassiveEffects;

	// AI 상태
	UPROPERTY(ReplicatedUsing = OnRep_CurrentAIState, BlueprintReadOnly, Category = "Minion|AI")
	EMinionAIState CurrentAIState;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentTarget, BlueprintReadOnly, Category = "Minion|AI")
	AActor* CurrentTarget;

	// 웨이포인트
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Minion|Navigation")
	TArray<FVector> Waypoints;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Minion|Navigation")
	int32 CurrentWaypointIndex;

	// 전투 데이터
	float LastAttackTime;
	TArray<AActor*> DetectedEnemies;

	// 델리게이트
public:
	UPROPERTY(BlueprintAssignable, Category = "Minion|Events")
	FOnMinionDeathSignature OnMinionDeath;

protected:
	// 초기화
	void InitializeAttributes();
	void InitializeAbilities();
	void SetupAIPerception();

	// AI 업데이트
	void UpdateAI(float DeltaTime);
	void UpdateMovement(float DeltaTime);
	void UpdateCombat(float DeltaTime);

	// 상태 전환
	void ChangeAIState(EMinionAIState NewState);

	// 이동
	void AdvanceToNextWaypoint();
	bool HasReachedWaypoint() const;
	void MoveTowardsWaypoint(float DeltaTime);

	// 타겟팅
	void UpdateTargeting();
	AActor* FindBestTarget();
	bool IsValidTarget(AActor* Target) const;
	float GetTargetPriority(AActor* Target) const;
	void DetectNearbyEnemies();

	// 전투
	void PerformAttack();
	void ApplyDamageToTarget(AActor* Target);
	bool CanAttack() const;
	bool IsInAttackRange(AActor* Target) const;

	// 체력 관련
	UFUNCTION()
	void OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator);

	UFUNCTION()
	void OnDeath(AActor* Instigator);

	// 리플리케이션
	UFUNCTION()
	void OnRep_CurrentAIState(EMinionAIState OldState);

	UFUNCTION()
	void OnRep_CurrentTarget(AActor* OldTarget);

	// 보상
	void DistributeRewards(AActor* Killer);
	void GiveGoldReward(AActor* Killer);
	void GiveExperienceReward(AActor* Killer);

	// 네트워크
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayDeathEffects();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayAttackEffects(AActor* Target);

	// 유틸리티
	float GetDistanceToTarget(AActor* Target) const;
	float GetDistanceToWaypoint() const;
	bool IsEnemyTeam(AActor* Target) const;
};
// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "ProximusTower.generated.h"

class UAbilitySystemComponent;
class UProximusAttributeSet;
class UProximusHealthComponent;
class USphereComponent;
class UProximusTeamComponent;
class UGameplayEffect;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTowerDestroyedSignature, AProximusTower*, DestroyedTower);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTowerTargetChangedSignature, AActor*, OldTarget, AActor*, NewTarget);

/**
 * 타워 타입 정의
 */
UENUM(BlueprintType)
enum class ETowerType : uint8
{
	T1_Outer		UMETA(DisplayName = "T1 Outer Tower"),
	T2_Inner		UMETA(DisplayName = "T2 Inner Tower"),
	Inhibitor		UMETA(DisplayName = "Inhibitor Tower")
};

/**
 * 타워 레ーン 정의
 */
UENUM(BlueprintType)
enum class ETowerLane : uint8
{
	Left			UMETA(DisplayName = "Left Lane"),
	Middle			UMETA(DisplayName = "Middle Lane"),
	Right			UMETA(DisplayName = "Right Lane"),
	Base			UMETA(DisplayName = "Base")
};

/**
 * Paragon 스타일의 MOBA 타워
 * - GAS 기반 체력/데미지 시스템
 * - 자동 타겟팅 및 공격
 * - Inhibitor 의존성
 * - 파괴 시 보상 지급
 */
UCLASS()
class PROXIMUS_API AProximusTower : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public:	
	AProximusTower();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// 타워 정보
	UFUNCTION(BlueprintCallable, Category = "Tower")
	ETowerType GetTowerType() const { return TowerType; }

	UFUNCTION(BlueprintCallable, Category = "Tower")
	ETowerLane GetTowerLane() const { return TowerLane; }

	UFUNCTION(BlueprintCallable, Category = "Tower")
	int32 GetTeamId() const;

	// 타워 상태
	UFUNCTION(BlueprintCallable, Category = "Tower")
	bool IsAlive() const { return bIsAlive; }

	UFUNCTION(BlueprintCallable, Category = "Tower")
	bool IsInvulnerable() const { return bIsInvulnerable; }

	// 타워 공격
	UFUNCTION(BlueprintCallable, Category = "Tower|Combat")
	AActor* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintCallable, Category = "Tower|Combat")
	float GetAttackRange() const { return AttackRange; }

	UFUNCTION(BlueprintCallable, Category = "Tower|Combat")
	float GetDetectionRange() const { return DetectionRange; }

	// 타워 파괴
	UFUNCTION(BlueprintCallable, Category = "Tower")
	void DestroyTower(AActor* Destroyer);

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
	USphereComponent* DetectionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* AttackRangeSphere;

	// 타워 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Config")
	ETowerType TowerType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Config")
	ETowerLane TowerLane;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Config")
	int32 TeamId;

	// 전투 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Combat")
	float AttackRange;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Combat")
	float DetectionRange;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Combat")
	float AttackRate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Combat")
	float BaseDamage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Combat")
	float DamageScalingPerHit;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Combat")
	int32 MaxDamageStacks;

	// 보상 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Rewards")
	int32 GoldReward;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Rewards")
	int32 ExperienceReward;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower|Rewards")
	float ExperienceShareRadius;

	// Gameplay Effects
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tower|Abilities")
	TSubclassOf<UGameplayEffect> TowerDamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tower|Abilities")
	TSubclassOf<UGameplayEffect> TowerInvulnerabilityEffect;

	// 상태
	UPROPERTY(ReplicatedUsing = OnRep_IsAlive, BlueprintReadOnly, Category = "Tower|State")
	bool bIsAlive;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Tower|State")
	bool bIsInvulnerable;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentTarget, BlueprintReadOnly, Category = "Tower|State")
	AActor* CurrentTarget;

	// 공격 관련
	float LastAttackTime;
	int32 CurrentDamageStacks;
	AActor* LastHitTarget;

	// 타겟팅
	TArray<AActor*> DetectedEnemies;

	// 델리게이트
public:
	UPROPERTY(BlueprintAssignable, Category = "Tower|Events")
	FOnTowerDestroyedSignature OnTowerDestroyed;

	UPROPERTY(BlueprintAssignable, Category = "Tower|Events")
	FOnTowerTargetChangedSignature OnTowerTargetChanged;

protected:
	// 초기화
	void InitializeAttributes();
	void InitializeAbilities();

	// 타겟팅
	void UpdateTargeting();
	AActor* FindBestTarget();
	bool IsValidTarget(AActor* Target) const;
	float GetTargetPriority(AActor* Target) const;

	// 전투
	void PerformAttack();
	void FireProjectile(AActor* Target);
	void ApplyDamageToTarget(AActor* Target);

	// 감지
	UFUNCTION()
	void OnDetectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 체력 관련
	UFUNCTION()
	void OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator);

	UFUNCTION()
	void OnDeath(AActor* Instigator);

	// 리플리케이션
	UFUNCTION()
	void OnRep_IsAlive();

	UFUNCTION()
	void OnRep_CurrentTarget(AActor* OldTarget);

	// 보상
	void DistributeRewards(AActor* Destroyer);
	void GiveGoldReward(AActor* Destroyer);
	void GiveExperienceReward(AActor* Destroyer);

	// 네트워크
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayDestructionEffects();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayAttackEffects(AActor* Target);

	// 유틸리티
	bool CanAttack() const;
	bool IsInAttackRange(AActor* Target) const;
	float GetDistanceToTarget(AActor* Target) const;
};
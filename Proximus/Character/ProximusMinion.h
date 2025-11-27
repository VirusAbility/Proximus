// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ProximusMinion.generated.h"

class UProximusAttributeSet;
class UAbilitySystemComponent;

/**
 * 미니언 타입 Enum
 */
UENUM(BlueprintType)
enum class EMinionType : uint8
{
	MeleeLane		UMETA(DisplayName = "Melee Lane"),		// 근접 라인 미니언
	RangedLane		UMETA(DisplayName = "Ranged Lane"),		// 원거리 라인 미니언
	SiegeLane		UMETA(DisplayName = "Siege Lane"),		// 공성 미니언
	SuperLane		UMETA(DisplayName = "Super Lane"),		// 슈퍼 미니언 (억제기 파괴 시)
	JungleSmall		UMETA(DisplayName = "Jungle Small"),	// 작은 정글 몬스터
	JungleMedium	UMETA(DisplayName = "Jungle Medium"),	// 중간 정글 몬스터
	JungleLarge		UMETA(DisplayName = "Jungle Large"),	// 큰 정글 몬스터
	JungleBuff		UMETA(DisplayName = "Jungle Buff"),		// 버프 정글 몬스터
	JungleBoss		UMETA(DisplayName = "Jungle Boss")		// 보스 정글 몬스터
};

/**
 * Proximus 미니언 기본 클래스
 * 
 * 기능:
 * - 자동 이동 (웨이포인트 기반)
 * - 자동 공격 (가까운 적 타겟팅)
 * - 죽음 시 골드/경험치 보상 지급
 * - 팀 시스템 연동
 * - AI 행동 (추격, 공격, 복귀)
 * 
 * TODO:
 * - 행동 트리 AI 구현
 * - 미니언 스폰 시스템
 * - 웨이브 관리 시스템
 * - 미니언 버프 시스템 (억제기 파괴 시)
 * - 시각 효과 (죽음, 공격)
 */
UCLASS()
class PROXIMUS_API AProximusMinion : public ACharacter
{
	GENERATED_BODY()

public:
	AProximusMinion();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 데미지 받기
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// =====================================================
	// 미니언 정보
	// =====================================================

	// 미니언 타입
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minion")
	EMinionType MinionType;

	// 팀 ID (1 = 블루팀, 2 = 레드팀)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Minion")
	int32 TeamId;

	// =====================================================
	// 스탯
	// =====================================================

	// 최대 체력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth;

	// 현재 체력
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Stats")
	float CurrentHealth;

	// 공격력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackDamage;

	// 공격 속도 (초당 공격 횟수)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackSpeed;

	// 공격 범위
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackRange;

	// 이동 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MovementSpeed;

	// =====================================================
	// AI 행동
	// =====================================================

	// 현재 타겟
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "AI")
	AActor* CurrentTarget;

	// 웨이포인트 목록 (이동 경로)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TArray<AActor*> Waypoints;

	// 현재 웨이포인트 인덱스
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "AI")
	int32 CurrentWaypointIndex;

	// 탐지 범위
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float DetectionRadius;

	// 추격 범위 (이 범위를 벗어나면 복귀)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float ChaseRadius;

	// =====================================================
	// 전투
	// =====================================================

	// 공격 (서버에서 호출)
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Attack();

	// 타겟 설정
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetTarget(AActor* NewTarget);

	// 타겟 찾기
	UFUNCTION(BlueprintCallable, Category = "Combat")
	AActor* FindNearestEnemy();

	// =====================================================
	// 이동
	// =====================================================

	// 다음 웨이포인트로 이동
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void MoveToNextWaypoint();

	// 타겟 추격
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void ChaseTarget();

	// 웨이포인트로 복귀
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void ReturnToPath();

	// =====================================================
	// 죽음
	// =====================================================

	// 죽음 처리
	UFUNCTION(BlueprintCallable, Category = "Death")
	void Die(AController* Killer);

	// 죽었는지 체크
	UFUNCTION(BlueprintPure, Category = "Death")
	bool IsDead() const { return bIsDead; }

//protected:
	// AI 업데이트 (타겟 찾기, 이동, 공격)
	void UpdateAI(float DeltaTime);

	// 공격 타이머
	FTimerHandle AttackTimerHandle;

	// 죽음 상태
	UPROPERTY(Replicated)
	bool bIsDead;

	// 마지막 공격 시간
	float LastAttackTime;

	// 스폰 위치 (복귀용)
	FVector SpawnLocation;
};
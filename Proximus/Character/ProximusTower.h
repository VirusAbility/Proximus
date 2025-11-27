// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProximusTower.generated.h"

/**
 * 타워 타입 Enum
 */
UENUM(BlueprintType)
enum class ETowerType : uint8
{
	T1Tower		UMETA(DisplayName = "T1 Tower"),	// 1차 타워
	T2Tower		UMETA(DisplayName = "T2 Tower"),	// 2차 타워
	Inhibitor	UMETA(DisplayName = "Inhibitor"),	// 억제기
	Core		UMETA(DisplayName = "Core")			// 코어 (넥서스)
};

/**
 * Proximus 타워 기본 클래스
 * 
 * 기능:
 * - 자동 공격 (범위 내 적 타겟팅)
 * - 우선순위 타겟팅 (Hero 우선)
 * - 파괴 시 골드/경험치 보상
 * - 무적 상태 (이전 타워가 살아있을 때)
 * - 팀 시스템 연동
 * 
 * TODO:
 * - 타워 방어 버프 (근처 아군 방어력 증가)
 * - 억제기 파괴 시 슈퍼 미니언 스폰
 * - 코어 파괴 시 게임 종료
 * - 타워 공격 시각 효과
 * - 타워 파괴 애니메이션
 */
UCLASS()
class PROXIMUS_API AProximusTower : public AActor
{
	GENERATED_BODY()
	
public:	
	AProximusTower();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 데미지 받기
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// =====================================================
	// 타워 정보
	// =====================================================

	// 타워 타입
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tower")
	ETowerType TowerType;

	// 팀 ID (1 = 블루팀, 2 = 레드팀)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Tower")
	int32 TeamId;

	// 레인 인덱스 (0 = 상단, 1 = 중단, 2 = 하단)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tower")
	int32 LaneIndex;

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

	// 물리 방어력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float PhysicalArmor;

	// 에너지 방어력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float EnergyArmor;

	// =====================================================
	// 무적 시스템
	// =====================================================

	// 무적 상태 (이전 타워가 살아있을 때)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Protection")
	bool bIsInvulnerable;

	// 보호하는 타워 (이 타워가 파괴되어야 공격 가능)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Protection")
	AProximusTower* ProtectingTower;

	// 무적 상태 업데이트
	UFUNCTION(BlueprintCallable, Category = "Protection")
	void UpdateInvulnerability();

	// =====================================================
	// 전투
	// =====================================================

	// 현재 타겟
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat")
	AActor* CurrentTarget;

	// 공격
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Attack();

	// 타겟 찾기 (우선순위: Hero > 미니언)
	UFUNCTION(BlueprintCallable, Category = "Combat")
	AActor* FindBestTarget();

	// 타겟 설정
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetTarget(AActor* NewTarget);

	// =====================================================
	// 파괴
	// =====================================================

	// 파괴 처리
	UFUNCTION(BlueprintCallable, Category = "Destruction")
	void DestroyTower(AController* Destroyer);

	// 파괴되었는지 체크
	UFUNCTION(BlueprintPure, Category = "Destruction")
	bool IsDestroyed() const { return bIsDestroyed; }

	// =====================================================
	// 컴포넌트
	// =====================================================

	// 메시 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* TowerMesh;

	// 공격 범위 표시 (디버그용)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class USphereComponent* AttackRangeSphere;

protected:
	// 전투 업데이트
	void UpdateCombat(float DeltaTime);

	// 파괴 상태
	UPROPERTY(Replicated)
	bool bIsDestroyed;

	// 마지막 공격 시간
	float LastAttackTime;
};
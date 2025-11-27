// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../AbilitySystem/ProximusLevelTable.h"
#include "ProximusGoldComponent.generated.h"

class UDataTable;
class AProximusPlayerState;

/**
 * 골드(Amber) 시스템을 관리하는 컴포넌트
 * PlayerState에 부착하여 사용
 * 
 * 기능:
 * - 골드 획득 및 소비
 * - 골드 공유 계산 (라스트힛 100%, 근처 아군 60% 균등 분배)
 * - 미니언/구조물/Hero 처치 보상
 * - Passive Gold (Global Drip) 지급
 * 
 * TODO:
 * - 골드 획득/소비 이벤트 델리게이트
 * - UI 업데이트 연동
 * - 골드 배율 적용 (이벤트 모드 등)
 * - 킬 스트릭 보너스
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROXIMUS_API UProximusGoldComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusGoldComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// =====================================================
	// 골드 시스템
	// =====================================================

	// 골드 획득 (서버에서만 호출)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gold")
	void AddGold(float Amount);

	// 골드 소비 (서버에서만 호출)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gold")
	bool SpendGold(float Amount);

	// 현재 골드 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Gold")
	float GetCurrentGold() const;

	// =====================================================
	// 보상 시스템
	// =====================================================

	// 미니언 처치 보상 (라스트힛 + 공유)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Bounty")
	void ProcessMinionKillBounty(FName MinionType, FVector MinionLocation);

	// 구조물 파괴 보상 (팀 전체 + 라스트힛 보너스)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Bounty")
	void ProcessStructureDestroyBounty(FName StructureType, FVector StructureLocation);

	// Hero 처치 보상 (킬 + 어시스트)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Bounty")
	void ProcessHeroKillBounty(int32 VictimLevel, FVector KillLocation);

	// 어시스트 보상
	UFUNCTION(BlueprintCallable, Category = "Proximus|Bounty")
	void ProcessAssistBounty(int32 VictimLevel);

	// =====================================================
	// 골드 공유 시스템
	// =====================================================

	// 골드를 근처 아군과 공유
	// LastHitterPS: 라스트힛 플레이어 (100% 골드)
	// Amount: 총 골드량
	// SourceLocation: 골드 발생 위치
	// SharedPercent: 공유 비율 (예: 0.6 = 60%)
	// ShareRadius: 공유 범위 (기본 2000)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gold")
	static void DistributeGoldToNearbyAllies(UWorld* World, AProximusPlayerState* LastHitterPS, float Amount, FVector SourceLocation, float SharedPercent = 0.6f, float ShareRadius = 2000.0f);

	// 팀 전체에 골드 지급
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gold")
	static void DistributeGoldToTeam(UWorld* World, int32 TeamId, float Amount);

	// =====================================================
	// DataTable 참조
	// =====================================================

	// 미니언 보상 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* MinionBountyTable;

	// 구조물 보상 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* StructureBountyTable;

	// Hero 처치 보상 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* HeroKillBountyTable;

protected:
	// PlayerState 참조 캐싱
	UPROPERTY()
	AProximusPlayerState* OwnerPlayerState;

	// 킬 스트릭 카운터
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|KillStreak")
	int32 KillingSpreeCount;

	// 킬 스트릭 배율 계산
	float GetKillingSpreeMultiplier() const;

public:
	// 킬 스트릭 증가
	UFUNCTION(BlueprintCallable, Category = "Proximus|KillStreak")
	void IncrementKillingSpree();

	// 킬 스트릭 리셋 (죽었을 때)
	UFUNCTION(BlueprintCallable, Category = "Proximus|KillStreak")
	void ResetKillingSpree();

	// =====================================================
	// 델리게이트
	// TODO: 블루프린트에서 바인딩 가능하도록 구현
	// =====================================================

	// 골드 획득 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoldGained, float, Amount);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnGoldGained OnGoldGained;

	// 골드 소비 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoldSpent, float, Amount);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnGoldSpent OnGoldSpent;
};
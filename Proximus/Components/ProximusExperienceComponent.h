// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../AbilitySystem/ProximusLevelTable.h"
#include "ProximusExperienceComponent.generated.h"

class UDataTable;
class AProximusPlayerState;
class UProximusAttributeSet;

/**
 * 경험치 및 레벨 시스템을 관리하는 컴포넌트
 * PlayerState에 부착하여 사용
 * 
 * 기능:
 * - 경험치 획득 및 누적
 * - 레벨업 체크 및 처리
 * - 레벨업 시 스탯 증가
 * - 스킬 포인트 부여
 * - 경험치 공유 계산 (2000 유닛 반경)
 * 
 * TODO:
 * - 레벨업 이벤트 델리게이트
 * - UI 업데이트 연동
 * - 경험치 배율 적용 (이벤트 모드 등)
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROXIMUS_API UProximusExperienceComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusExperienceComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// =====================================================
	// 경험치 시스템
	// =====================================================

	// 경험치 획득 (서버에서만 호출)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Experience")
	void AddExperience(float Amount);

	// 현재 레벨 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Experience")
	int32 GetCurrentLevel() const;

	// 현재 경험치 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Experience")
	float GetCurrentExperience() const;

	// 다음 레벨까지 필요한 경험치
	UFUNCTION(BlueprintPure, Category = "Proximus|Experience")
	float GetRequiredExperienceForNextLevel() const;

	// 현재 레벨 경험치 진행도 (0.0 ~ 1.0)
	UFUNCTION(BlueprintPure, Category = "Proximus|Experience")
	float GetLevelProgress() const;

	// 최대 레벨 도달 여부
	UFUNCTION(BlueprintPure, Category = "Proximus|Experience")
	bool IsMaxLevel() const { return GetCurrentLevel() >= MaxLevel; }

	// =====================================================
	// 경험치 공유 시스템
	// =====================================================

	// 경험치를 근처 아군과 공유 (2000 유닛 반경)
	// Amount: 총 경험치량
	// SourceLocation: 경험치 발생 위치 (미니언, 구조물 등)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Experience")
	static void DistributeExperienceToNearbyAllies(UWorld* World, FVector SourceLocation, float Amount, int32 TeamId, float ShareRadius = 2000.0f);

	// =====================================================
	// DataTable 참조
	// =====================================================

	// Hero 레벨 커브 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* HeroLevelCurveTable;

protected:
	// 레벨업 체크 및 처리
	void CheckAndProcessLevelUp();

	// 레벨업 실행
	void LevelUp(const FProximusHeroLevelData& LevelData);

	// 레벨 데이터 가져오기
	FProximusHeroLevelData* GetLevelData(int32 Level) const;

	// 최대 레벨 (20)
	UPROPERTY(EditDefaultsOnly, Category = "Experience")
	int32 MaxLevel;

	// 이전 레벨 캐싱 (레벨업 감지용)
	int32 CachedLevel;

	// PlayerState 참조 캐싱
	UPROPERTY()
	AProximusPlayerState* OwnerPlayerState;

	UPROPERTY()
	UProximusAttributeSet* AttributeSet;

public:
	// =====================================================
	// 델리게이트
	// TODO: 블루프린트에서 바인딩 가능하도록 구현
	// =====================================================

	// 레벨업 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLevelUp, int32, NewLevel, int32, SkillPoints);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnLevelUp OnLevelUp;

	// 경험치 획득 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnExperienceGained, float, Amount);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnExperienceGained OnExperienceGained;
};
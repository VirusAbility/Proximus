// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Proximus/Systems/ProximusGemSystem.h"
#include "ProximusGemComponent.generated.h"

class UDataTable;
class AProximusPlayerState;
class UProximusAttributeSet;
class UProximusAttributeSystem;

/**
 * Gem 관리 컴포넌트
 * PlayerState에 부착하여 사용
 * 
 * 기능:
 * - Gem 빌드 관리 (게임 시작 전 선택)
 * - 속성 레벨 달성 시 자동 Gem 활성화
 * - Gem 효과 적용 (패시브/트리거)
 * - Gem 스탯 보너스 적용
 * 
 * Paragon Gem 시스템:
 * - 게임 시작 전 각 속성별로 5개 Gem 선택
 * - 속성 레벨 1, 7, 13, 19, 25 달성 시 자동 활성화
 * - 활성화된 Gem은 즉시 효과 적용
 * 
 * TODO:
 * - Gem 효과 트리거 이벤트 처리
 * - Gem 효과 비주얼 이펙트
 * - Gem 조합 시너지 시스템
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROXIMUS_API UProximusGemComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusGemComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// =====================================================
	// Gem 빌드 관리
	// =====================================================

	// Gem 빌드 설정 (게임 시작 전)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gem")
	void SetGemBuild(const FProximusGemBuild& NewGemBuild);

	// 현재 Gem 빌드 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Gem")
	FProximusGemBuild GetCurrentGemBuild() const { return CurrentGemBuild; }

	// =====================================================
	// Gem 활성화
	// =====================================================

	// 속성 레벨 체크 및 Gem 활성화
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gem")
	void CheckAndActivateGems();

	// 특정 Gem 활성화 가능 여부
	UFUNCTION(BlueprintPure, Category = "Proximus|Gem")
	bool CanActivateGem(FName GemID) const;

	// Gem 활성화
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gem")
	bool ActivateGem(FName GemID);

	// =====================================================
	// Gem 정보 조회
	// =====================================================

	// 활성화된 모든 Gem 정보
	UFUNCTION(BlueprintPure, Category = "Proximus|Gem")
	TArray<FEquippedGemInfo> GetActiveGems() const;

	// 특정 속성의 활성화된 Gem 수
	UFUNCTION(BlueprintPure, Category = "Proximus|Gem")
	int32 GetActiveGemCountForAttribute(const FString& AttributeType) const;

	// 특정 Gem이 활성화되어 있는지 체크
	UFUNCTION(BlueprintPure, Category = "Proximus|Gem")
	bool IsGemActive(FName GemID) const;

	// =====================================================
	// Gem 효과 처리
	// =====================================================

	// Gem 효과 트리거 (OnHit, OnKill 등)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gem")
	void TriggerGemEffect(EGemEffectType EffectType, AActor* Target = nullptr);

	// =====================================================
	// DataTable 참조
	// =====================================================

	// Gem 데이터 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* GemDataTable;

protected:
	// Gem 데이터 가져오기
	FProximusGemData* GetGemData(FName GemID) const;

	// Gem 스탯 보너스 적용
	void ApplyGemStatBonus(const FProximusGemData& GemData);

	// Gem 패시브 효과 적용
	void ApplyGemPassiveEffect(const FProximusGemData& GemData);

	// 속성 레벨에서 Gem 티어 계산
	EGemTier GetGemTierFromLevel(int32 AttributeLevel) const;

	// 현재 Gem 빌드
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Gem")
	FProximusGemBuild CurrentGemBuild;

	// 활성화된 Gem 목록
	UPROPERTY(ReplicatedUsing = OnRep_ActiveGems, BlueprintReadOnly, Category = "Proximus|Gem")
	TArray<FEquippedGemInfo> ActiveGems;

	// PlayerState 참조 캐싱
	UPROPERTY()
	AProximusPlayerState* OwnerPlayerState;

	UPROPERTY()
	UProximusAttributeSet* AttributeSet;

	UPROPERTY()
	UProximusAttributeSystem* AttributeSystem;

	// =====================================================
	// 복제 콜백
	// =====================================================

	UFUNCTION()
	void OnRep_ActiveGems();

public:
	// =====================================================
	// 델리게이트
	// TODO: 블루프린트에서 바인딩 가능하도록 구현
	// =====================================================

	// Gem 활성화 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGemActivated, FName, GemID, EGemTier, Tier);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnGemActivated OnGemActivated;

	// Gem 효과 발동 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGemEffectTriggered, FName, GemID, EGemEffectType, EffectType, AActor*, Target);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnGemEffectTriggered OnGemEffectTriggered;
};
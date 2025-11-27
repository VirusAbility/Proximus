// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../AbilitySystem/ProximusLevelTable.h"
#include "ProximusAttributeSystem.generated.h"

class UDataTable;
class AProximusPlayerState;
class UProximusAttributeSet;

/**
 * 속성 타입 Enum
 * Paragon의 Agility, Intellect, Vitality 시스템
 */
UENUM(BlueprintType)
enum class EAttributeType : uint8
{
	Agility		UMETA(DisplayName = "Agility"),		// 민첩 (물리 딜러)
	Intellect	UMETA(DisplayName = "Intellect"),	// 지능 (마법 딜러)
	Vitality	UMETA(DisplayName = "Vitality")		// 생명력 (탱커)
};

/**
 * 속성 포인트 정보 구조체
 */
USTRUCT(BlueprintType)
struct FAttributePointInfo
{
	GENERATED_BODY()

	// 속성 타입
	UPROPERTY(BlueprintReadOnly)
	EAttributeType AttributeType;

	// 현재 레벨 (구매한 횟수)
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentLevel;

	// Pip (카드 구매에 사용)
	UPROPERTY(BlueprintReadOnly)
	int32 Pips;

	FAttributePointInfo()
		: AttributeType(EAttributeType::Agility)
		, CurrentLevel(0)
		, Pips(0)
	{
	}
};

/**
 * 속성 포인트 시스템 컴포넌트
 * PlayerState에 부착하여 사용
 * 
 * Paragon 시스템:
 * - 1000 Gold = 1 속성 포인트
 * - 속성 포인트 구매 시 즉시 스탯 증가 + Pip 획득
 * - Pip은 카드 구매에 사용 (카드마다 필요 Pip 다름)
 * - 특별 레벨 (1, 7, 13, 19, 25)에는 추가 보너스
 * 
 * 기능:
 * - 속성 포인트 구매 (Agility/Intellect/Vitality)
 * - 스탯 자동 증가
 * - Pip 관리
 * - 특별 레벨 보너스 적용
 * 
 * TODO:
 * - 카드 시스템 연동
 * - 속성 리셋 기능
 * - UI 업데이트 델리게이트
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROXIMUS_API UProximusAttributeSystem : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusAttributeSystem();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// =====================================================
	// 속성 포인트 구매
	// =====================================================

	// 속성 포인트 구매 (1000 Gold)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Attribute")
	bool PurchaseAttributePoint(EAttributeType AttributeType);

	// 속성 포인트 구매 가능 여부 체크
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	bool CanPurchaseAttributePoint(EAttributeType AttributeType) const;

	// 속성 포인트 구매 비용
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	float GetAttributePointCost() const { return AttributePointCost; }

	// =====================================================
	// 속성 정보 조회
	// =====================================================

	// 특정 속성의 현재 레벨
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	int32 GetAttributeLevel(EAttributeType AttributeType) const;

	// 특정 속성의 Pip 수
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	int32 GetAttributePips(EAttributeType AttributeType) const;

	// 모든 속성 정보 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	TArray<FAttributePointInfo> GetAllAttributeInfo() const;

	// 총 속성 포인트 (모든 속성 레벨 합산)
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	int32 GetTotalAttributePoints() const;

	// 특별 레벨 여부 체크 (1, 7, 13, 19, 25)
	UFUNCTION(BlueprintPure, Category = "Proximus|Attribute")
	static bool IsSpecialLevel(int32 Level);

	// =====================================================
	// DataTable 참조
	// =====================================================

	// 속성 보너스 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* AttributeBonusTable;

protected:
	// 속성 포인트 적용 (스탯 증가 + Pip 획득)
	void ApplyAttributeBonus(EAttributeType AttributeType, int32 NewLevel);

	// 속성 레벨에 맞는 보너스 데이터 가져오기
	FProximusAttributeBonusData* GetAttributeBonusData(EAttributeType AttributeType, int32 Level, bool bIsSpecialLevel);

	// 속성 포인트 비용 (1000 Gold)
	UPROPERTY(EditDefaultsOnly, Category = "Attribute")
	float AttributePointCost;

	// Agility 정보
	UPROPERTY(ReplicatedUsing = OnRep_AgilityInfo, BlueprintReadOnly, Category = "Proximus|Attribute")
	FAttributePointInfo AgilityInfo;

	// Intellect 정보
	UPROPERTY(ReplicatedUsing = OnRep_IntellectInfo, BlueprintReadOnly, Category = "Proximus|Attribute")
	FAttributePointInfo IntellectInfo;

	// Vitality 정보
	UPROPERTY(ReplicatedUsing = OnRep_VitalityInfo, BlueprintReadOnly, Category = "Proximus|Attribute")
	FAttributePointInfo VitalityInfo;

	// PlayerState 참조 캐싱
	UPROPERTY()
	AProximusPlayerState* OwnerPlayerState;

	UPROPERTY()
	UProximusAttributeSet* AttributeSet;

	// =====================================================
	// 복제 콜백
	// =====================================================

	UFUNCTION()
	void OnRep_AgilityInfo();

	UFUNCTION()
	void OnRep_IntellectInfo();

	UFUNCTION()
	void OnRep_VitalityInfo();

public:
	// =====================================================
	// 델리게이트
	// TODO: 블루프린트에서 바인딩 가능하도록 구현
	// =====================================================

	// 속성 포인트 구매 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAttributePurchased, EAttributeType, AttributeType, int32, NewLevel);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnAttributePurchased OnAttributePurchased;
};
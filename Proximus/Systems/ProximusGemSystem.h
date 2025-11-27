// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ProximusGemSystem.generated.h"

/**
 * Gem 티어 (속성 레벨 요구사항)
 */
UENUM(BlueprintType)
enum class EGemTier : uint8
{
	Tier1	UMETA(DisplayName = "Tier 1 (Level 1)"),	// 레벨 1
	Tier2	UMETA(DisplayName = "Tier 2 (Level 7)"),	// 레벨 7
	Tier3	UMETA(DisplayName = "Tier 3 (Level 13)"),	// 레벨 13
	Tier4	UMETA(DisplayName = "Tier 4 (Level 19)"),	// 레벨 19
	Tier5	UMETA(DisplayName = "Tier 5 (Level 25)")	// 레벨 25
};

/**
 * Gem 효과 타입
 */
UENUM(BlueprintType)
enum class EGemEffectType : uint8
{
	Passive			UMETA(DisplayName = "Passive"),			// 패시브 효과 (항상 적용)
	OnHit			UMETA(DisplayName = "On Hit"),			// 공격 시 발동
	OnKill			UMETA(DisplayName = "On Kill"),			// 처치 시 발동
	OnDamaged		UMETA(DisplayName = "On Damaged"),		// 피격 시 발동
	OnCritical		UMETA(DisplayName = "On Critical"),		// 크리티컬 시 발동
	OnAbilityUse	UMETA(DisplayName = "On Ability Use")	// 스킬 사용 시 발동
};

/**
 * Gem 데이터 구조체
 * DataTable: DT_Gems
 * 
 * Paragon Gem 시스템:
 * - 속성 레벨 1, 7, 13, 19, 25 달성 시 자동 해금
 * - 게임 시작 전 각 티어별로 Gem 선택 (덱에 포함)
 * - Tier 3~5는 추가 스탯 보너스 제공
 */
USTRUCT(BlueprintType)
struct FProximusGemData : public FTableRowBase
{
	GENERATED_BODY()

	// Gem ID (고유 식별자)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	FName GemID;

	// Gem 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	FText GemName;

	// Gem 설명
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	FText GemDescription;

	// Gem 티어 (레벨 요구사항)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	EGemTier Tier;

	// 필요 속성 타입
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	FString RequiredAttribute; // "Agility", "Intellect", "Vitality"

	// 필요 속성 레벨
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	int32 RequiredAttributeLevel;

	// Gem 효과 타입
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	EGemEffectType EffectType;

	// 효과 수치 (데미지 증가%, 쿨다운 감소% 등)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	float EffectValue;

	// 효과 지속시간 (초, 0이면 즉시 효과)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gem")
	float EffectDuration;

	// =====================================================
	// Tier 3~5 추가 스탯 (1000 Gold 상당)
	// Tier 3, 4: 스탯 1개
	// Tier 5: 스탯 2개
	// =====================================================

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float MaxHealthBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float MaxManaBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float HealthRegenBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float ManaRegenBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float PhysicalDamageBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float EnergyDamageBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float AttackSpeedBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float CriticalChanceBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float CriticalBonusBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float PhysicalArmorBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float EnergyArmorBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus Stats")
	float MovementSpeedBonus;

	// UI 아이콘
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSoftObjectPtr<UTexture2D> GemIcon;

	FProximusGemData()
		: GemID(NAME_None)
		, GemName(FText::GetEmpty())
		, GemDescription(FText::GetEmpty())
		, Tier(EGemTier::Tier1)
		, RequiredAttribute(TEXT(""))
		, RequiredAttributeLevel(1)
		, EffectType(EGemEffectType::Passive)
		, EffectValue(0.0f)
		, EffectDuration(0.0f)
		, MaxHealthBonus(0.0f)
		, MaxManaBonus(0.0f)
		, HealthRegenBonus(0.0f)
		, ManaRegenBonus(0.0f)
		, PhysicalDamageBonus(0.0f)
		, EnergyDamageBonus(0.0f)
		, AttackSpeedBonus(0.0f)
		, CriticalChanceBonus(0.0f)
		, CriticalBonusBonus(0.0f)
		, PhysicalArmorBonus(0.0f)
		, EnergyArmorBonus(0.0f)
		, MovementSpeedBonus(0.0f)
	{
	}
};

/**
 * 장착된 Gem 정보
 */
USTRUCT(BlueprintType)
struct FEquippedGemInfo
{
	GENERATED_BODY()

	// Gem ID
	UPROPERTY(BlueprintReadOnly)
	FName GemID;

	// Gem 티어
	UPROPERTY(BlueprintReadOnly)
	EGemTier Tier;

	// 속성 타입
	UPROPERTY(BlueprintReadOnly)
	FString AttributeType;

	// Gem 데이터 참조
	UPROPERTY(BlueprintReadOnly)
	FProximusGemData GemData;

	// 활성화 여부 (속성 레벨 도달 시 자동 활성화)
	UPROPERTY(BlueprintReadOnly)
	bool bIsActive;

	FEquippedGemInfo()
		: GemID(NAME_None)
		, Tier(EGemTier::Tier1)
		, AttributeType(TEXT(""))
		, bIsActive(false)
	{
	}
};

/**
 * Gem 빌드 (게임 시작 전 구성)
 */
USTRUCT(BlueprintType)
struct FProximusGemBuild
{
	GENERATED_BODY()

	// Agility Gem 목록 (5개: Tier 1~5)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gems")
	TArray<FName> AgilityGems;

	// Intellect Gem 목록 (5개: Tier 1~5)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gems")
	TArray<FName> IntellectGems;

	// Vitality Gem 목록 (5개: Tier 1~5)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gems")
	TArray<FName> VitalityGems;

	FProximusGemBuild()
	{
		AgilityGems.SetNum(5);
		IntellectGems.SetNum(5);
		VitalityGems.SetNum(5);
	}
};
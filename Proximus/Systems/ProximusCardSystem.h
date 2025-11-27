// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ProximusCardSystem.generated.h"

/**
 * 카드 타입 Enum
 */
UENUM(BlueprintType)
enum class ECardType : uint8
{
	Equipment	UMETA(DisplayName = "Equipment"),	// 장비 카드 (패시브 스탯 증가)
	Upgrade		UMETA(DisplayName = "Upgrade"),		// 업그레이드 카드 (장비 강화)
	Active		UMETA(DisplayName = "Active")		// 액티브 카드 (사용 가능한 스킬)
};

/**
 * 카드 Affinity (속성 요구사항)
 * 카드 구매/장착 시 필요한 속성
 */
UENUM(BlueprintType)
enum class ECardAffinity : uint8
{
	Agility		UMETA(DisplayName = "Agility"),		// 민첩 (물리 딜러)
	Intellect	UMETA(DisplayName = "Intellect"),	// 지능 (마법 딜러)
	Vitality	UMETA(DisplayName = "Vitality"),	// 생명력 (탱커)
	Universal	UMETA(DisplayName = "Universal")	// 범용 (모든 역할)
};

/**
 * 카드 등급
 */
UENUM(BlueprintType)
enum class ECardRarity : uint8
{
	Common		UMETA(DisplayName = "Common"),		// 일반
	Uncommon	UMETA(DisplayName = "Uncommon"),	// 고급
	Rare		UMETA(DisplayName = "Rare"),		// 희귀
	Epic		UMETA(DisplayName = "Epic"),		// 영웅
	Legendary	UMETA(DisplayName = "Legendary")	// 전설
};

/**
 * 카드 데이터 구조체
 * DataTable: DT_Cards
 */
USTRUCT(BlueprintType)
struct FProximusCardData : public FTableRowBase
{
	GENERATED_BODY()

	// 카드 ID (고유 식별자)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName CardID;

	// 카드 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FText CardName;

	// 카드 설명
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FText CardDescription;

	// 카드 타입
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	ECardType CardType;

	// 카드 Affinity (속성 요구사항)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	ECardAffinity Affinity;

	// 카드 등급
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	ECardRarity Rarity;

	// 필요 Pip (속성 포인트로 획득한 Pip)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 RequiredPips;

	// 필요 속성 레벨 (예: Agility 7 이상)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 RequiredAttributeLevel;

	// =====================================================
	// 카드 효과 (스탯 증가)
	// =====================================================

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxHealthBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxManaBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float HealthRegenBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float ManaRegenBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float PhysicalDamageBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float EnergyDamageBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float AttackSpeedBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float CriticalChanceBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float CriticalBonusBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float PhysicalArmorBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float EnergyArmorBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float PhysicalPenetrationBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float EnergyPenetrationBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float LifestealBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float CooldownReductionBonus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MovementSpeedBonus;

	// =====================================================
	// 액티브 카드 전용
	// =====================================================

	// 쿨다운 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Active")
	float Cooldown;

	// 마나 소비
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Active")
	float ManaCost;

	// 액티브 효과 설명
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Active")
	FText ActiveEffectDescription;

	// =====================================================
	// UI
	// =====================================================

	// 카드 아이콘 (텍스처 경로)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSoftObjectPtr<UTexture2D> CardIcon;

	FProximusCardData()
		: CardID(NAME_None)
		, CardName(FText::GetEmpty())
		, CardDescription(FText::GetEmpty())
		, CardType(ECardType::Equipment)
		, Affinity(ECardAffinity::Universal)
		, Rarity(ECardRarity::Common)
		, RequiredPips(0)
		, RequiredAttributeLevel(0)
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
		, PhysicalPenetrationBonus(0.0f)
		, EnergyPenetrationBonus(0.0f)
		, LifestealBonus(0.0f)
		, CooldownReductionBonus(0.0f)
		, MovementSpeedBonus(0.0f)
		, Cooldown(0.0f)
		, ManaCost(0.0f)
		, ActiveEffectDescription(FText::GetEmpty())
	{
	}
};

/**
 * 장착된 카드 정보
 */
USTRUCT(BlueprintType)
struct FEquippedCardInfo
{
	GENERATED_BODY()

	// 카드 ID
	UPROPERTY(BlueprintReadOnly)
	FName CardID;

	// 슬롯 인덱스 (0~5)
	UPROPERTY(BlueprintReadOnly)
	int32 SlotIndex;

	// 카드 데이터 참조
	UPROPERTY(BlueprintReadOnly)
	FProximusCardData CardData;

	FEquippedCardInfo()
		: CardID(NAME_None)
		, SlotIndex(-1)
	{
	}
};

/**
 * 덱 정보 구조체
 * 게임 시작 전 구성한 카드 덱
 */
USTRUCT(BlueprintType)
struct FProximusDeckInfo
{
	GENERATED_BODY()

	// 덱 이름
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	FText DeckName;

	// 덱에 포함된 카드 ID 목록 (최대 40장)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	TArray<FName> CardIDs;

	// Hero 전용 덱 (특정 Hero에만 사용 가능)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	FName HeroID;

	FProximusDeckInfo()
		: DeckName(FText::FromString(TEXT("New Deck")))
		, HeroID(NAME_None)
	{
	}
};
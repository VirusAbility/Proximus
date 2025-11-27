// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ProximusLevelTable.generated.h"

/**
 * Hero 레벨별 경험치 요구량 및 보상 정보
 * DataTable: DT_HeroLevelCurve
 * 
 * Paragon Wiki 기반:
 * - 레벨 1 → 2: 110 XP
 * - 레벨 15까지 스킬 레벨업 가능
 * - 레벨 20까지 추가 체력/마나 증가
 */
USTRUCT(BlueprintType)
struct FProximusHeroLevelData : public FTableRowBase
{
	GENERATED_BODY()

	// 해당 레벨 (1~20)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	int32 Level;

	// 이 레벨에 도달하기 위해 필요한 경험치 (이전 레벨로부터)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	float RequiredXP;

	// 누적 경험치 (레벨 1부터의 총합)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	float CumulativeXP;

	// 레벨업 시 부여되는 스킬 포인트 (보통 1)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	int32 SkillPoints;

	// 레벨업 시 증가하는 체력
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float HealthBonus;

	// 레벨업 시 증가하는 마나
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float ManaBonus;

	// 레벨업 시 증가하는 Physical Damage
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float PhysicalDamageBonus;

	// 레벨업 시 증가하는 Energy Damage
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float EnergyDamageBonus;

	// 레벨업 시 증가하는 Attack Speed (%)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float AttackSpeedBonus;

	FProximusHeroLevelData()
		: Level(1)
		, RequiredXP(0.0f)
		, CumulativeXP(0.0f)
		, SkillPoints(0)
		, HealthBonus(0.0f)
		, ManaBonus(0.0f)
		, PhysicalDamageBonus(0.0f)
		, EnergyDamageBonus(0.0f)
		, AttackSpeedBonus(0.0f)
	{
	}
};

/**
 * 미니언/몬스터 처치 시 골드 및 경험치 보상
 * DataTable: DT_MinionBounty
 */
USTRUCT(BlueprintType)
struct FProximusMinionBountyData : public FTableRowBase
{
	GENERATED_BODY()

	// 미니언/몬스터 타입 (예: MeleeLane, RangedLane, Siege, JungleBuff)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	FName MinionType;

	// 골드 보상 (라스트힛 시 100%)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float GoldBounty;

	// 경험치 보상
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float XPBounty;

	// 근처 아군 골드 공유 비율 (Paragon: 0.6 = 60%)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sharing")
	float SharedGoldPercent;

	// 경험치 공유 반경 (Paragon: 2000 유닛)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sharing")
	float SharedXPRadius;

	FProximusMinionBountyData()
		: MinionType(NAME_None)
		, GoldBounty(0.0f)
		, XPBounty(0.0f)
		, SharedGoldPercent(0.6f)
		, SharedXPRadius(2000.0f)
	{
	}
};

/**
 * 구조물(타워) 파괴 시 보상
 * DataTable: DT_StructureBounty
 */
USTRUCT(BlueprintType)
struct FProximusStructureBountyData : public FTableRowBase
{
	GENERATED_BODY()

	// 구조물 타입 (예: T1Tower, T2Tower, Inhibitor, Core)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure")
	FName StructureType;

	// 팀 전체에 지급되는 골드
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float TeamGoldBounty;

	// 파괴한 플레이어에게 추가 지급되는 골드
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float LastHitGoldBonus;

	// 경험치 보상
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float XPBounty;

	// 경험치 공유 반경
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sharing")
	float SharedXPRadius;

	FProximusStructureBountyData()
		: StructureType(NAME_None)
		, TeamGoldBounty(0.0f)
		, LastHitGoldBonus(0.0f)
		, XPBounty(0.0f)
		, SharedXPRadius(2000.0f)
	{
	}
};

/**
 * Hero 처치 시 보상 (킬/어시스트)
 * DataTable: DT_HeroKillBounty
 */
USTRUCT(BlueprintType)
struct FProximusHeroKillBountyData : public FTableRowBase
{
	GENERATED_BODY()

	// 상대 Hero 레벨
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kill")
	int32 VictimLevel;

	// 기본 킬 골드
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float BaseKillGold;

	// 연속 킬 보너스 배율
	// 예: KillingSpree 3 = 1.2배
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float KillingSpreeMultiplier;

	// 경험치 보상
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bounty")
	float XPBounty;

	// 어시스트 골드 비율 (킬 골드의 %)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assist")
	float AssistGoldPercent;

	// 어시스트 경험치 비율 (킬 경험치의 %)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assist")
	float AssistXPPercent;

	// 어시스트 판정 시간 (초, 마지막 데미지로부터)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assist")
	float AssistTimeWindow;

	FProximusHeroKillBountyData()
		: VictimLevel(1)
		, BaseKillGold(300.0f)
		, KillingSpreeMultiplier(1.0f)
		, XPBounty(0.0f)
		, AssistGoldPercent(0.5f)
		, AssistXPPercent(0.5f)
		, AssistTimeWindow(10.0f)
	{
	}
};

/**
 * Passive Gold (Global Drip) 설정
 * DataTable: DT_GlobalGoldDrip
 */
USTRUCT(BlueprintType)
struct FProximusGlobalGoldDripData : public FTableRowBase
{
	GENERATED_BODY()

	// 게임 시간 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float GameTime;

	// 초당 지급되는 골드
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gold")
	float GoldPerSecond;

	FProximusGlobalGoldDripData()
		: GameTime(0.0f)
		, GoldPerSecond(1.0f)
	{
	}
};

/**
 * Attribute (속성) 포인트 구매 시 스탯 보너스
 * DataTable: DT_AttributeBonuses
 * 
 * Paragon:
 * - Agility: +1.47% Attack Speed, +1.08 Physical Armor
 * - Intellect: +12.6 Mana, +4.8% Mana Regen
 * - Vitality: +21.6 Health, +0.528 Health Regen
 */
USTRUCT(BlueprintType)
struct FProximusAttributeBonusData : public FTableRowBase
{
	GENERATED_BODY()

	// 속성 타입 (Agility, Intellect, Vitality)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	FName AttributeType;

	// 속성 레벨 (1, 2, 3, ... 또는 특별 레벨 1, 7, 13, 19, 25)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	int32 AttributeLevel;

	// 특별 레벨 여부 (1, 7, 13, 19, 25는 추가 보너스)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	bool bIsSpecialLevel;

	// MaxHealth 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float HealthBonus;

	// MaxMana 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float ManaBonus;

	// Physical Damage 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float PhysicalDamageBonus;

	// Energy Damage 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float EnergyDamageBonus;

	// Attack Speed 증가량 (%)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float AttackSpeedBonus;

	// Physical Armor 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float PhysicalArmorBonus;

	// Energy Armor 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float EnergyArmorBonus;

	// Health Regen 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float HealthRegenBonus;

	// Mana Regen 증가량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float ManaRegenBonus;

	// Cooldown Reduction 증가량 (%)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float CooldownReductionBonus;

	FProximusAttributeBonusData()
		: AttributeType(NAME_None)
		, AttributeLevel(1)
		, bIsSpecialLevel(false)
		, HealthBonus(0.0f)
		, ManaBonus(0.0f)
		, PhysicalDamageBonus(0.0f)
		, EnergyDamageBonus(0.0f)
		, AttackSpeedBonus(0.0f)
		, PhysicalArmorBonus(0.0f)
		, EnergyArmorBonus(0.0f)
		, HealthRegenBonus(0.0f)
		, ManaRegenBonus(0.0f)
		, CooldownReductionBonus(0.0f)
	{
	}
};
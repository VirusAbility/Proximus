// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ProximusGameplayAbility.generated.h"

class AProximusHeroBase;
class UProximusAbilitySystemComponent;

/**
 * 어빌리티 타입
 */
UENUM(BlueprintType)
enum class EProximusAbilityType : uint8
{
	Basic			UMETA(DisplayName = "Basic Ability"),
	Ultimate		UMETA(DisplayName = "Ultimate Ability"),
	Passive			UMETA(DisplayName = "Passive Ability")
};

/**
 * 어빌리티 타겟 타입
 */
UENUM(BlueprintType)
enum class EProximusAbilityTargetType : uint8
{
	NoTarget		UMETA(DisplayName = "No Target"),
	PointTarget		UMETA(DisplayName = "Point Target"),
	UnitTarget		UMETA(DisplayName = "Unit Target"),
	Toggle			UMETA(DisplayName = "Toggle")
};

/**
 * 어빌리티 데미지 타입
 */
UENUM(BlueprintType)
enum class EProximusDamageType : uint8
{
	Physical		UMETA(DisplayName = "Physical Damage"),
	Magical			UMETA(DisplayName = "Magical Damage"),
	True			UMETA(DisplayName = "True Damage")
};

/**
 * Proximus 게임플레이 어빌리티 베이스 클래스
 * - Paragon 스타일 스킬 시스템
 * - 레벨업 시스템
 * - 쿨다운 관리
 * - 마나 비용
 */
UCLASS()
class PROXIMUS_API UProximusGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UProximusGameplayAbility();

	// 어빌리티 정보
	UFUNCTION(BlueprintCallable, Category = "Ability")
	EProximusAbilityType GetAbilityType() const { return AbilityType; }

	UFUNCTION(BlueprintCallable, Category = "Ability")
	EProximusAbilityTargetType GetTargetType() const { return TargetType; }

	UFUNCTION(BlueprintCallable, Category = "Ability")
	int32 GetAbilityLevel() const { return CurrentLevel; }

	UFUNCTION(BlueprintCallable, Category = "Ability")
	int32 GetMaxAbilityLevel() const { return MaxLevel; }

	UFUNCTION(BlueprintCallable, Category = "Ability")
	bool CanLevelUp() const;

	// 레벨업
	UFUNCTION(BlueprintCallable, Category = "Ability")
	void LevelUpAbility();

	// 범위/거리 정보
	UFUNCTION(BlueprintCallable, Category = "Ability")
	float GetCastRange() const;

	UFUNCTION(BlueprintCallable, Category = "Ability")
	float GetRadius() const;

	// 비용 정보
	UFUNCTION(BlueprintCallable, Category = "Ability")
	float GetManaCost() const;

	UFUNCTION(BlueprintCallable, Category = "Ability")
	float GetCooldown() const;

	// 데미지 계산
	UFUNCTION(BlueprintCallable, Category = "Ability")
	float GetAbilityDamage() const;

protected:
	// 어빌리티 설정
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Config")
	EProximusAbilityType AbilityType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Config")
	EProximusAbilityTargetType TargetType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Config")
	EProximusDamageType DamageType;

	// 레벨 설정
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Level")
	int32 MaxLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Level")
	int32 UnlockHeroLevel;

	UPROPERTY(BlueprintReadOnly, Category = "Ability|Level")
	int32 CurrentLevel;

	// 범위/거리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Range")
	TArray<float> CastRangePerLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Range")
	TArray<float> RadiusPerLevel;

	// 비용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Cost")
	TArray<float> ManaCostPerLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Cost")
	TArray<float> CooldownPerLevel;

	// 데미지
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Damage")
	TArray<float> BaseDamagePerLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Damage")
	float AttackPowerScaling;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Damage")
	float AbilityPowerScaling;

	// Gameplay Effects
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Effects")
	TSubclassOf<UGameplayEffect> DamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Effects")
	TSubclassOf<UGameplayEffect> CooldownEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability|Effects")
	TSubclassOf<UGameplayEffect> CostEffect;

	// 헬퍼
	AProximusHeroBase* GetHeroOwner() const;
	UProximusAbilitySystemComponent* GetProximusASC() const;

	// 유틸리티
	float GetValueAtLevel(const TArray<float>& Values, int32 Level) const;
};
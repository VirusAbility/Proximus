// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ProximusAttributeSet.generated.h"

// 어트리뷰트 접근자 매크로 (UE 4.27.2 방식)
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Proximus Hero의 기본 능력치 세트
 * 
 * TODO: 추가 구현 필요 사항
 * - PreAttributeChange: 값 변경 전 클램핑 처리 (HP는 MaxHP를 초과할 수 없음)
 * - PostGameplayEffectExecute: 데미지 계산 로직 구현 (방어력, 관통력 적용)
 * - OnRep 함수들: 클라이언트 UI 업데이트 처리 (HP바, 마나바 등)
 * - 레벨별 스탯 성장 곡선 적용 (DataTable 연동)
 * - 카드 시스템 연동 (장비 카드로 스탯 증가)
 * - 버프/디버프 효과 계산
 * - Health Regen/Mana Regen 틱 시스템 구현
 * - Lifesteal 계산 (Physical Damage 기반)
 */
UCLASS()
class PROXIMUS_API UProximusAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UProximusAttributeSet();

	// 네트워크 복제 설정
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 어트리뷰트 변경 전 처리 (클램핑 등)
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	// Gameplay Effect 실행 후 처리 (데미지 계산 등)
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	// =====================================================
	// 기본 능력치 (Vital Attributes)
	// =====================================================

	// 체력 (현재 HP)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Vital", ReplicatedUsing = OnRep_Health)
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Health)

	// 최대 체력
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Vital", ReplicatedUsing = OnRep_MaxHealth)
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, MaxHealth)

	// 체력 재생 (초당 회복량)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Vital", ReplicatedUsing = OnRep_HealthRegen)
	FGameplayAttributeData HealthRegen;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, HealthRegen)

	// 마나 (현재 Mana)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Vital", ReplicatedUsing = OnRep_Mana)
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Mana)

	// 최대 마나
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Vital", ReplicatedUsing = OnRep_MaxMana)
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, MaxMana)

	// 마나 재생 (초당 회복량)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Vital", ReplicatedUsing = OnRep_ManaRegen)
	FGameplayAttributeData ManaRegen;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, ManaRegen)

	// =====================================================
	// 공격 능력치 (Offensive Attributes)
	// =====================================================

	// 물리 공격력 (Physical Damage - 기본 공격에 사용)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_PhysicalDamage)
	FGameplayAttributeData PhysicalDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, PhysicalDamage)

	// 에너지 공격력 (Energy Damage - 스킬 공격에 사용)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_EnergyDamage)
	FGameplayAttributeData EnergyDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, EnergyDamage)

	// 치명타 확률 (0.0 ~ 1.0, 예: 0.25 = 25%)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_CriticalChance)
	FGameplayAttributeData CriticalChance;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CriticalChance)

	// 치명타 추가 데미지 배율 (예: 0.5 = +50% 추가 데미지, 총 150%)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_CriticalBonus)
	FGameplayAttributeData CriticalBonus;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CriticalBonus)

	// 공격 속도 (1.0 = 100%, 1.5 = 150% 속도)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_AttackSpeed)
	FGameplayAttributeData AttackSpeed;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, AttackSpeed)

	// 물리 관통력 (Physical Penetration - 적의 Physical Armor 무시)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_PhysicalPenetration)
	FGameplayAttributeData PhysicalPenetration;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, PhysicalPenetration)

	// 에너지 관통력 (Energy Penetration - 적의 Energy Armor 무시)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Offensive", ReplicatedUsing = OnRep_EnergyPenetration)
	FGameplayAttributeData EnergyPenetration;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, EnergyPenetration)

	// =====================================================
	// 방어 능력치 (Defensive Attributes)
	// =====================================================

	// 물리 방어력 (Physical Armor - Physical Damage 감소)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_PhysicalArmor)
	FGameplayAttributeData PhysicalArmor;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, PhysicalArmor)

	// 에너지 방어력 (Energy Armor - Energy Damage 감소)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_EnergyArmor)
	FGameplayAttributeData EnergyArmor;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, EnergyArmor)

	// 생명력 흡수 (Lifesteal - 0.0 ~ 1.0, 예: 0.2 = 20% 흡혈)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Defensive", ReplicatedUsing = OnRep_Lifesteal)
	FGameplayAttributeData Lifesteal;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Lifesteal)

	// =====================================================
	// 유틸리티 능력치 (Utility Attributes)
	// =====================================================

	// 쿨다운 감소 (0.0 ~ 1.0, 예: 0.4 = 40% 쿨다운 감소)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Utility", ReplicatedUsing = OnRep_CooldownReduction)
	FGameplayAttributeData CooldownReduction;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CooldownReduction)

	// 이동 속도 (Movement Speed - UE4 단위 cm/s)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Utility", ReplicatedUsing = OnRep_MovementSpeed)
	FGameplayAttributeData MovementSpeed;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, MovementSpeed)

	// =====================================================
	// 레벨/경험치 (Progression)
	// =====================================================

	// 레벨 (1 ~ 15)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression", ReplicatedUsing = OnRep_Level)
	FGameplayAttributeData Level;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Level)

	// 경험치
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression", ReplicatedUsing = OnRep_Experience)
	FGameplayAttributeData Experience;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, Experience)

	// 카드 포인트 (CXP - 카드 구매/업그레이드에 사용)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression", ReplicatedUsing = OnRep_CardPoints)
	FGameplayAttributeData CardPoints;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, CardPoints)

	// =====================================================
	// 메타 어트리뷰트 (계산용, 복제 안됨)
	// =====================================================

	// 받은 물리 데미지 (임시 계산용)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingPhysicalDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, IncomingPhysicalDamage)

	// 받은 에너지 데미지 (임시 계산용)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingEnergyDamage;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, IncomingEnergyDamage)

	// 받은 힐 (임시 계산용)
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingHealing;
	ATTRIBUTE_ACCESSORS(UProximusAttributeSet, IncomingHealing)

protected:
	// =====================================================
	// 네트워크 복제 콜백 함수들
	// TODO: 각 함수에서 UI 업데이트 델리게이트 브로드캐스트
	// =====================================================

	UFUNCTION()
	virtual void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	virtual void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	virtual void OnRep_HealthRegen(const FGameplayAttributeData& OldHealthRegen);

	UFUNCTION()
	virtual void OnRep_Mana(const FGameplayAttributeData& OldMana);

	UFUNCTION()
	virtual void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana);

	UFUNCTION()
	virtual void OnRep_ManaRegen(const FGameplayAttributeData& OldManaRegen);

	UFUNCTION()
	virtual void OnRep_PhysicalDamage(const FGameplayAttributeData& OldPhysicalDamage);

	UFUNCTION()
	virtual void OnRep_EnergyDamage(const FGameplayAttributeData& OldEnergyDamage);

	UFUNCTION()
	virtual void OnRep_CriticalChance(const FGameplayAttributeData& OldCriticalChance);

	UFUNCTION()
	virtual void OnRep_CriticalBonus(const FGameplayAttributeData& OldCriticalBonus);

	UFUNCTION()
	virtual void OnRep_AttackSpeed(const FGameplayAttributeData& OldAttackSpeed);

	UFUNCTION()
	virtual void OnRep_PhysicalPenetration(const FGameplayAttributeData& OldPhysicalPenetration);

	UFUNCTION()
	virtual void OnRep_EnergyPenetration(const FGameplayAttributeData& OldEnergyPenetration);

	UFUNCTION()
	virtual void OnRep_PhysicalArmor(const FGameplayAttributeData& OldPhysicalArmor);

	UFUNCTION()
	virtual void OnRep_EnergyArmor(const FGameplayAttributeData& OldEnergyArmor);

	UFUNCTION()
	virtual void OnRep_Lifesteal(const FGameplayAttributeData& OldLifesteal);

	UFUNCTION()
	virtual void OnRep_CooldownReduction(const FGameplayAttributeData& OldCooldownReduction);

	UFUNCTION()
	virtual void OnRep_MovementSpeed(const FGameplayAttributeData& OldMovementSpeed);

	UFUNCTION()
	virtual void OnRep_Level(const FGameplayAttributeData& OldLevel);

	UFUNCTION()
	virtual void OnRep_Experience(const FGameplayAttributeData& OldExperience);

	UFUNCTION()
	virtual void OnRep_CardPoints(const FGameplayAttributeData& OldCardPoints);

private:
	// 물리 데미지 적용 헬퍼 함수
	// Paragon 방어력 공식: DR = (A - AP) / (100 + (A - AP) + 10 × (HL - 1))
	// - 레벨당 +10 방어력 보너스 포함 (관통력으로 무시 불가)
	// - 크리티컬 계산 포함
	// - Lifesteal 처리 포함
	void ApplyPhysicalDamage(const FGameplayEffectModCallbackData& Data);

	// 에너지 데미지 적용 헬퍼 함수
	// Physical Damage와 동일한 공식 적용
	void ApplyEnergyDamage(const FGameplayEffectModCallbackData& Data);

	// 힐 적용 헬퍼 함수
	void ApplyHealing(const FGameplayEffectModCallbackData& Data);

	// Lifesteal 계산 헬퍼 함수
	// NOTE: 더 이상 사용하지 않음 - ApplyPhysicalDamage에서 직접 처리
	void ProcessLifesteal(float DamageDealt);
};
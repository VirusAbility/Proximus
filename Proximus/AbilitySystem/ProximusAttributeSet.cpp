// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusAttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffect.h"
#include "GameplayEffectExtension.h"

UProximusAttributeSet::UProximusAttributeSet()
{
	// 기본값 설정
	// TODO: DataTable에서 Hero별 초기값 로드하도록 변경
	
	// 기본 체력/마나
	Health = 500.0f;
	MaxHealth = 500.0f;
	HealthRegen = 5.0f; // 초당 5 HP 회복
	Mana = 300.0f;
	MaxMana = 300.0f;
	ManaRegen = 3.0f; // 초당 3 Mana 회복

	// 기본 공격력
	PhysicalDamage = 50.0f;
	EnergyDamage = 0.0f;
	CriticalChance = 0.0f;
	CriticalBonus = 0.5f; // 크리티컬 시 +50% 추가 데미지 (총 150%)
	AttackSpeed = 1.0f;
	PhysicalPenetration = 0.0f;
	EnergyPenetration = 0.0f;

	// 기본 방어력
	PhysicalArmor = 20.0f;
	EnergyArmor = 20.0f;
	Lifesteal = 0.0f;

	// 유틸리티
	CooldownReduction = 0.0f;
	MovementSpeed = 600.0f; // UE4 기본 이동속도

	// 레벨 관련
	Level = 1.0f;
	Experience = 0.0f;
	CardPoints = 0.0f;

	// 메타 어트리뷰트
	IncomingPhysicalDamage = 0.0f;
	IncomingEnergyDamage = 0.0f;
	IncomingHealing = 0.0f;
}

void UProximusAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 모든 어트리뷰트 복제 설정
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, HealthRegen, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, ManaRegen, COND_None, REPNOTIFY_Always);
	
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, PhysicalDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, EnergyDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CriticalChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CriticalBonus, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, AttackSpeed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, PhysicalPenetration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, EnergyPenetration, COND_None, REPNOTIFY_Always);
	
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, PhysicalArmor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, EnergyArmor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Lifesteal, COND_None, REPNOTIFY_Always);
	
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CooldownReduction, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, MovementSpeed, COND_None, REPNOTIFY_Always);
	
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Level, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, Experience, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UProximusAttributeSet, CardPoints, COND_None, REPNOTIFY_Always);
}

void UProximusAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	// 값 변경 전 클램핑 처리
	// TODO: 버프로 인한 최대값 초과 허용 여부 결정
	
	if (Attribute == GetHealthAttribute())
	{
		// 체력은 0 이상, MaxHealth 이하
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetManaAttribute())
	{
		// 마나는 0 이상, MaxMana 이하
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
	else if (Attribute == GetAttackSpeedAttribute())
	{
		// 공격 속도는 최소 0.1, 최대 3.0
		NewValue = FMath::Clamp(NewValue, 0.1f, 3.0f);
	}
	else if (Attribute == GetCriticalChanceAttribute())
	{
		// 크리티컬 확률은 0% ~ 100%
		NewValue = FMath::Clamp(NewValue, 0.0f, 1.0f);
	}
	else if (Attribute == GetCriticalBonusAttribute())
	{
		// 크리티컬 보너스는 최소 0% (음수 불가)
		NewValue = FMath::Max(NewValue, 0.0f);
	}
	else if (Attribute == GetLifestealAttribute())
	{
		// 흡혈은 0% ~ 100%
		NewValue = FMath::Clamp(NewValue, 0.0f, 1.0f);
	}
	else if (Attribute == GetCooldownReductionAttribute())
	{
		// 쿨다운 감소는 0% ~ 80% (너무 높으면 밸런스 붕괴)
		// Paragon은 최대 30%였지만 Proximus는 80%로 설정
		NewValue = FMath::Clamp(NewValue, 0.0f, 0.8f);
	}
	else if (Attribute == GetMovementSpeedAttribute())
	{
		// Paragon 기반: 최소 150, 최대 1000
		NewValue = FMath::Clamp(NewValue, 150.0f, 1000.0f);
	}
	else if (Attribute == GetLevelAttribute())
	{
		// 레벨은 1 ~ 15
		NewValue = FMath::Clamp(NewValue, 1.0f, 15.0f);
	}
	else if (Attribute == GetPhysicalArmorAttribute() || Attribute == GetEnergyArmorAttribute())
	{
		// 방어력은 음수 가능 (방어력 감소 디버프)
		// 최대값 제한은 없음 (스택 가능)
	}
	else if (Attribute == GetPhysicalPenetrationAttribute() || Attribute == GetEnergyPenetrationAttribute())
	{
		// 관통력은 0 이상
		NewValue = FMath::Max(NewValue, 0.0f);
	}
}

void UProximusAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	FGameplayEffectContextHandle Context = Data.EffectSpec.GetContext();
	UAbilitySystemComponent* SourceASC = Context.GetOriginalInstigatorAbilitySystemComponent();
	const FGameplayTagContainer& SourceTags = *Data.EffectSpec.CapturedSourceTags.GetAggregatedTags();

	// TODO: Gameplay Tag로 데미지/힐 타입 구분
	// 예: "Damage.Physical", "Damage.Energy", "Healing"
	// TODO: 크리티컬 계산 추가 (랜덤으로 CriticalChance 체크)

	// 물리 데미지 처리
	if (Data.EvaluatedData.Attribute == GetIncomingPhysicalDamageAttribute())
	{
		ApplyPhysicalDamage(Data);
	}
	// 에너지 데미지 처리
	else if (Data.EvaluatedData.Attribute == GetIncomingEnergyDamageAttribute())
	{
		ApplyEnergyDamage(Data);
	}
	// 힐 처리
	else if (Data.EvaluatedData.Attribute == GetIncomingHealingAttribute())
	{
		ApplyHealing(Data);
	}
	// MaxHealth 변경 시 현재 Health 비율 유지
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		// TODO: 옵션에 따라 비율 유지 또는 값 유지 선택
		// 현재는 MaxHealth가 변경되어도 Health는 그대로 유지
		// 단, Health가 MaxHealth를 초과하면 클램핑
		SetHealth(FMath::Min(GetHealth(), GetMaxHealth()));
	}
	// MaxMana 변경 시 현재 Mana 비율 유지
	else if (Data.EvaluatedData.Attribute == GetMaxManaAttribute())
	{
		// TODO: 옵션에 따라 비율 유지 또는 값 유지 선택
		SetMana(FMath::Min(GetMana(), GetMaxMana()));
	}
	// 레벨업 처리
	else if (Data.EvaluatedData.Attribute == GetLevelAttribute())
	{
		// TODO: 레벨업 시 스탯 증가, 스킬 포인트 부여, 이벤트 브로드캐스트
		// TODO: 카드 포인트 +3 증가
		int32 NewLevel = static_cast<int32>(GetLevel());
		SetCardPoints(GetCardPoints() + 3.0f);
		
		// TODO: DataTable에서 레벨별 스탯 성장치 적용
	}

	// 사망 체크
	if (GetHealth() <= 0.0f)
	{
		// TODO: 사망 이벤트 브로드캐스트
		// TODO: Hero Character에 사망 처리 위임
	}
}

void UProximusAttributeSet::ApplyPhysicalDamage(const FGameplayEffectModCallbackData& Data)
{
	float DamageAmount = GetIncomingPhysicalDamage();
	SetIncomingPhysicalDamage(0.0f); // 메타 어트리뷰트 리셋

	if (DamageAmount <= 0.0f)
	{
		return;
	}

	// 크리티컬 계산 (Physical Damage만 크리 적용)
	bool bIsCritical = false;
	if (FMath::FRand() < GetCriticalChance())
	{
		DamageAmount *= (1.0f + GetCriticalBonus());
		bIsCritical = true;
		// TODO: 크리티컬 이벤트 브로드캐스트 (UI 표시용)
	}

	// Paragon 방어력 공식
	// DamageReduction = (Armor - Penetration) / (100 + (Armor - Penetration) + 10 × (HeroLevel - 1))
	// FinalDamage = RawDamage × (1 - DamageReduction)
	
	float CurrentLevel = GetLevel();
	float EffectiveArmor = GetPhysicalArmor() - GetPhysicalPenetration();
	
	// 레벨당 +10 방어력 보너스 (관통력으로 무시 불가)
	float LevelArmorBonus = 10.0f * (CurrentLevel - 1.0f);
	
	// 데미지 감소율 계산
	float DamageReduction = EffectiveArmor / (100.0f + EffectiveArmor + LevelArmorBonus);
	
	// 감소율은 0% ~ 100% 사이로 클램핑
	DamageReduction = FMath::Clamp(DamageReduction, 0.0f, 1.0f);
	
	// 최종 데미지 = 원본 데미지 × (1 - 감소율)
	float FinalDamage = DamageAmount * (1.0f - DamageReduction);

	// TODO: 데미지 타입별 추가 보정 (예: 트루 데미지는 방어력 무시)

	// 체력 감소
	const float NewHealth = GetHealth() - FinalDamage;
	SetHealth(FMath::Max(NewHealth, 0.0f));

	// Lifesteal 처리 (공격자가 있는 경우)
	FGameplayEffectContextHandle Context = Data.EffectSpec.GetContext();
	if (UAbilitySystemComponent* SourceASC = Context.GetOriginalInstigatorAbilitySystemComponent())
	{
		// 공격자의 AttributeSet에서 Lifesteal 가져오기
		if (UProximusAttributeSet* SourceAttrSet = const_cast<UProximusAttributeSet*>(SourceASC->GetSet<UProximusAttributeSet>()))
		{
			float LifestealAmount = FinalDamage * SourceAttrSet->GetLifesteal();
			if (LifestealAmount > 0.0f)
			{
				// 공격자 체력 회복
				float SourceNewHealth = SourceAttrSet->GetHealth() + LifestealAmount;
				SourceAttrSet->SetHealth(FMath::Min(SourceNewHealth, SourceAttrSet->GetMaxHealth()));
				// TODO: Lifesteal 이펙트 표시
			}
		}
	}

	// TODO: 데미지 이벤트 브로드캐스트 (UI 업데이트용)
	// TODO: 데미지 텍스트 스폰 (크리티컬은 다른 색상/크기)
	// TODO: 히트 이펙트 재생
}

void UProximusAttributeSet::ApplyEnergyDamage(const FGameplayEffectModCallbackData& Data)
{
	float DamageAmount = GetIncomingEnergyDamage();
	SetIncomingEnergyDamage(0.0f); // 메타 어트리뷰트 리셋

	if (DamageAmount <= 0.0f)
	{
		return;
	}

	// 크리티컬 계산 (스킬도 크리 가능)
	bool bIsCritical = false;
	if (FMath::FRand() < GetCriticalChance())
	{
		DamageAmount *= (1.0f + GetCriticalBonus());
		bIsCritical = true;
		// TODO: 크리티컬 이벤트 브로드캐스트
	}

	// Paragon 방어력 공식 (Energy Armor)
	float CurrentLevel = GetLevel();
	float EffectiveArmor = GetEnergyArmor() - GetEnergyPenetration();
	
	// 레벨당 +10 방어력 보너스 (관통력으로 무시 불가)
	float LevelArmorBonus = 10.0f * (CurrentLevel - 1.0f);
	
	// 데미지 감소율 계산
	float DamageReduction = EffectiveArmor / (100.0f + EffectiveArmor + LevelArmorBonus);
	
	// 감소율은 0% ~ 100% 사이로 클램핑
	DamageReduction = FMath::Clamp(DamageReduction, 0.0f, 1.0f);
	
	// 최종 데미지
	float FinalDamage = DamageAmount * (1.0f - DamageReduction);

	// 체력 감소
	const float NewHealth = GetHealth() - FinalDamage;
	SetHealth(FMath::Max(NewHealth, 0.0f));

	// TODO: 데미지 이벤트 브로드캐스트
	// TODO: 스킬 데미지 텍스트 스폰 (다른 색상)
}

void UProximusAttributeSet::ApplyHealing(const FGameplayEffectModCallbackData& Data)
{
	const float HealAmount = GetIncomingHealing();
	SetIncomingHealing(0.0f); // 메타 어트리뷰트 리셋

	if (HealAmount <= 0.0f)
	{
		return;
	}

	// TODO: 힐 증폭 스탯 적용 (있다면)
	const float FinalHeal = HealAmount;

	// 체력 회복 (MaxHealth 초과 불가)
	const float NewHealth = GetHealth() + FinalHeal;
	SetHealth(FMath::Min(NewHealth, GetMaxHealth()));

	// TODO: 힐 이벤트 브로드캐스트 (UI 업데이트용)
	// TODO: 힐 이펙트 스폰 (초록색 파티클 등)
}

void UProximusAttributeSet::ProcessLifesteal(float DamageDealt)
{
	// 이 함수는 더 이상 사용하지 않음
	// Lifesteal은 ApplyPhysicalDamage에서 직접 처리됨
}

// =====================================================
// 네트워크 복제 콜백 함수들
// =====================================================

void UProximusAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Health, OldHealth);
	// TODO: UI 업데이트 델리게이트 브로드캐스트
}

void UProximusAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, MaxHealth, OldMaxHealth);
	// TODO: UI 업데이트 델리게이트 브로드캐스트
}

void UProximusAttributeSet::OnRep_HealthRegen(const FGameplayAttributeData& OldHealthRegen)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, HealthRegen, OldHealthRegen);
	// TODO: 체력 재생 이펙트 적용/업데이트
}

void UProximusAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Mana, OldMana);
	// TODO: UI 업데이트 델리게이트 브로드캐스트
}

void UProximusAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, MaxMana, OldMaxMana);
	// TODO: UI 업데이트 델리게이트 브로드캐스트
}

void UProximusAttributeSet::OnRep_ManaRegen(const FGameplayAttributeData& OldManaRegen)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, ManaRegen, OldManaRegen);
	// TODO: 마나 재생 이펙트 적용/업데이트
}

void UProximusAttributeSet::OnRep_PhysicalDamage(const FGameplayAttributeData& OldPhysicalDamage)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, PhysicalDamage, OldPhysicalDamage);
}

void UProximusAttributeSet::OnRep_EnergyDamage(const FGameplayAttributeData& OldEnergyDamage)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, EnergyDamage, OldEnergyDamage);
}

void UProximusAttributeSet::OnRep_CriticalChance(const FGameplayAttributeData& OldCriticalChance)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CriticalChance, OldCriticalChance);
}

void UProximusAttributeSet::OnRep_CriticalBonus(const FGameplayAttributeData& OldCriticalBonus)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CriticalBonus, OldCriticalBonus);
}

void UProximusAttributeSet::OnRep_AttackSpeed(const FGameplayAttributeData& OldAttackSpeed)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, AttackSpeed, OldAttackSpeed);
}

void UProximusAttributeSet::OnRep_PhysicalPenetration(const FGameplayAttributeData& OldPhysicalPenetration)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, PhysicalPenetration, OldPhysicalPenetration);
}

void UProximusAttributeSet::OnRep_EnergyPenetration(const FGameplayAttributeData& OldEnergyPenetration)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, EnergyPenetration, OldEnergyPenetration);
}

void UProximusAttributeSet::OnRep_PhysicalArmor(const FGameplayAttributeData& OldPhysicalArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, PhysicalArmor, OldPhysicalArmor);
}

void UProximusAttributeSet::OnRep_EnergyArmor(const FGameplayAttributeData& OldEnergyArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, EnergyArmor, OldEnergyArmor);
}

void UProximusAttributeSet::OnRep_Lifesteal(const FGameplayAttributeData& OldLifesteal)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Lifesteal, OldLifesteal);
}

void UProximusAttributeSet::OnRep_CooldownReduction(const FGameplayAttributeData& OldCooldownReduction)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CooldownReduction, OldCooldownReduction);
	// TODO: 모든 어빌리티의 쿨다운 재계산
}

void UProximusAttributeSet::OnRep_MovementSpeed(const FGameplayAttributeData& OldMovementSpeed)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, MovementSpeed, OldMovementSpeed);
	// TODO: CharacterMovementComponent의 MaxWalkSpeed 업데이트
}

void UProximusAttributeSet::OnRep_Level(const FGameplayAttributeData& OldLevel)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Level, OldLevel);
	// TODO: 레벨업 이벤트 브로드캐스트
	// TODO: 레벨업 이펙트/사운드 재생
}

void UProximusAttributeSet::OnRep_Experience(const FGameplayAttributeData& OldExperience)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, Experience, OldExperience);
	// TODO: UI 업데이트 델리게이트 브로드캐스트
}

void UProximusAttributeSet::OnRep_CardPoints(const FGameplayAttributeData& OldCardPoints)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UProximusAttributeSet, CardPoints, OldCardPoints);
	// TODO: UI 업데이트 델리게이트 브로드캐스트
	// TODO: 카드 샵 UI 업데이트
}
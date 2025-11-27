// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusGemComponent.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Systems/ProximusAttributeSystem.h"
#include "Net/UnrealNetwork.h"

UProximusGemComponent::UProximusGemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	OwnerPlayerState = nullptr;
	AttributeSet = nullptr;
	AttributeSystem = nullptr;
}

void UProximusGemComponent::BeginPlay()
{
	Super::BeginPlay();

	// PlayerState 참조 캐싱
	OwnerPlayerState = Cast<AProximusPlayerState>(GetOwner());
	if (OwnerPlayerState)
	{
		AttributeSet = OwnerPlayerState->GetAttributeSet();
		AttributeSystem = OwnerPlayerState->FindComponentByClass<UProximusAttributeSystem>();
	}

	// 게임 시작 시 Gem 활성화 체크
	if (GetOwner()->HasAuthority())
	{
		CheckAndActivateGems();
	}
}

void UProximusGemComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UProximusGemComponent, CurrentGemBuild);
	DOREPLIFETIME(UProximusGemComponent, ActiveGems);
}

// =====================================================
// Gem 빌드 관리
// =====================================================

void UProximusGemComponent::SetGemBuild(const FProximusGemBuild& NewGemBuild)
{
	if (GetOwner()->HasAuthority())
	{
		CurrentGemBuild = NewGemBuild;
		
		// Gem 빌드 설정 후 활성화 가능한 Gem 체크
		CheckAndActivateGems();
	}
}

// =====================================================
// Gem 활성화
// =====================================================

void UProximusGemComponent::CheckAndActivateGems()
{
	if (!GetOwner()->HasAuthority() || !AttributeSystem)
	{
		return;
	}

	// Agility Gem 체크
	for (FName GemID : CurrentGemBuild.AgilityGems)
	{
		if (GemID != NAME_None && CanActivateGem(GemID) && !IsGemActive(GemID))
		{
			ActivateGem(GemID);
		}
	}

	// Intellect Gem 체크
	for (FName GemID : CurrentGemBuild.IntellectGems)
	{
		if (GemID != NAME_None && CanActivateGem(GemID) && !IsGemActive(GemID))
		{
			ActivateGem(GemID);
		}
	}

	// Vitality Gem 체크
	for (FName GemID : CurrentGemBuild.VitalityGems)
	{
		if (GemID != NAME_None && CanActivateGem(GemID) && !IsGemActive(GemID))
		{
			ActivateGem(GemID);
		}
	}
}

bool UProximusGemComponent::CanActivateGem(FName GemID) const
{
	if (!AttributeSystem || GemID == NAME_None)
	{
		return false;
	}

	// Gem 데이터 가져오기
	FProximusGemData* GemData = GetGemData(GemID);
	if (!GemData)
	{
		return false;
	}

	// 속성 레벨 체크
	int32 AttributeLevel = 0;
	if (GemData->RequiredAttribute == TEXT("Agility"))
	{
		AttributeLevel = AttributeSystem->GetAttributeLevel(EAttributeType::Agility);
	}
	else if (GemData->RequiredAttribute == TEXT("Intellect"))
	{
		AttributeLevel = AttributeSystem->GetAttributeLevel(EAttributeType::Intellect);
	}
	else if (GemData->RequiredAttribute == TEXT("Vitality"))
	{
		AttributeLevel = AttributeSystem->GetAttributeLevel(EAttributeType::Vitality);
	}

	return AttributeLevel >= GemData->RequiredAttributeLevel;
}

bool UProximusGemComponent::ActivateGem(FName GemID)
{
	if (!GetOwner()->HasAuthority() || !AttributeSet)
	{
		return false;
	}

	// 이미 활성화되어 있으면 실패
	if (IsGemActive(GemID))
	{
		return false;
	}

	// 활성화 가능 여부 체크
	if (!CanActivateGem(GemID))
	{
		return false;
	}

	// Gem 데이터 가져오기
	FProximusGemData* GemData = GetGemData(GemID);
	if (!GemData)
	{
		return false;
	}

	// 활성화된 Gem 목록에 추가
	FEquippedGemInfo NewGem;
	NewGem.GemID = GemID;
	NewGem.Tier = GemData->Tier;
	NewGem.AttributeType = GemData->RequiredAttribute;
	NewGem.GemData = *GemData;
	NewGem.bIsActive = true;

	ActiveGems.Add(NewGem);

	// Gem 스탯 보너스 적용
	ApplyGemStatBonus(*GemData);

	// Gem 패시브 효과 적용
	if (GemData->EffectType == EGemEffectType::Passive)
	{
		ApplyGemPassiveEffect(*GemData);
	}

	// TODO: Gem 활성화 이벤트 브로드캐스트
	// OnGemActivated.Broadcast(GemID, GemData->Tier);

	// TODO: Gem 활성화 이펙트/사운드
	UE_LOG(LogTemp, Log, TEXT("[Gem] Activated: %s (Tier %d)"), *GemID.ToString(), (int32)GemData->Tier);

	return true;
}

// =====================================================
// Gem 정보 조회
// =====================================================

TArray<FEquippedGemInfo> UProximusGemComponent::GetActiveGems() const
{
	return ActiveGems;
}

int32 UProximusGemComponent::GetActiveGemCountForAttribute(const FString& AttributeType) const
{
	int32 Count = 0;
	
	for (const FEquippedGemInfo& GemInfo : ActiveGems)
	{
		if (GemInfo.AttributeType == AttributeType)
		{
			Count++;
		}
	}
	
	return Count;
}

bool UProximusGemComponent::IsGemActive(FName GemID) const
{
	for (const FEquippedGemInfo& GemInfo : ActiveGems)
	{
		if (GemInfo.GemID == GemID)
		{
			return true;
		}
	}
	return false;
}

// =====================================================
// Gem 효과 처리
// =====================================================

void UProximusGemComponent::TriggerGemEffect(EGemEffectType EffectType, AActor* Target)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	// 해당 효과 타입의 모든 활성화된 Gem 찾기
	for (const FEquippedGemInfo& GemInfo : ActiveGems)
	{
		if (GemInfo.GemData.EffectType == EffectType)
		{
			// TODO: Gem 효과 실행
			// 예: OnHit - 추가 데미지
			// 예: OnKill - 체력 회복
			// 예: OnCritical - 이동 속도 증가

			// TODO: Gem 효과 이벤트 브로드캐스트
			// OnGemEffectTriggered.Broadcast(GemInfo.GemID, EffectType, Target);

			UE_LOG(LogTemp, Log, TEXT("[Gem] Effect Triggered: %s (%s)"), 
				*GemInfo.GemID.ToString(), 
				*UEnum::GetValueAsString(EffectType)
			);
		}
	}
}

// =====================================================
// 헬퍼 함수
// =====================================================

FProximusGemData* UProximusGemComponent::GetGemData(FName GemID) const
{
	if (!GemDataTable)
	{
		return nullptr;
	}

	return GemDataTable->FindRow<FProximusGemData>(GemID, TEXT(""));
}

void UProximusGemComponent::ApplyGemStatBonus(const FProximusGemData& GemData)
{
	if (!AttributeSet)
	{
		return;
	}

	// Tier 3~5는 추가 스탯 보너스 제공
	if (GemData.Tier < EGemTier::Tier3)
	{
		return;
	}

	// 스탯 보너스 적용
	if (GemData.MaxHealthBonus > 0.0f)
	{
		AttributeSet->SetMaxHealth(AttributeSet->GetMaxHealth() + GemData.MaxHealthBonus);
	}

	if (GemData.MaxManaBonus > 0.0f)
	{
		AttributeSet->SetMaxMana(AttributeSet->GetMaxMana() + GemData.MaxManaBonus);
	}

	if (GemData.HealthRegenBonus > 0.0f)
	{
		AttributeSet->SetHealthRegen(AttributeSet->GetHealthRegen() + GemData.HealthRegenBonus);
	}

	if (GemData.ManaRegenBonus > 0.0f)
	{
		AttributeSet->SetManaRegen(AttributeSet->GetManaRegen() + GemData.ManaRegenBonus);
	}

	if (GemData.PhysicalDamageBonus > 0.0f)
	{
		AttributeSet->SetPhysicalDamage(AttributeSet->GetPhysicalDamage() + GemData.PhysicalDamageBonus);
	}

	if (GemData.EnergyDamageBonus > 0.0f)
	{
		AttributeSet->SetEnergyDamage(AttributeSet->GetEnergyDamage() + GemData.EnergyDamageBonus);
	}

	if (GemData.AttackSpeedBonus > 0.0f)
	{
		AttributeSet->SetAttackSpeed(AttributeSet->GetAttackSpeed() + GemData.AttackSpeedBonus);
	}

	if (GemData.CriticalChanceBonus > 0.0f)
	{
		AttributeSet->SetCriticalChance(AttributeSet->GetCriticalChance() + GemData.CriticalChanceBonus);
	}

	if (GemData.CriticalBonusBonus > 0.0f)
	{
		AttributeSet->SetCriticalBonus(AttributeSet->GetCriticalBonus() + GemData.CriticalBonusBonus);
	}

	if (GemData.PhysicalArmorBonus > 0.0f)
	{
		AttributeSet->SetPhysicalArmor(AttributeSet->GetPhysicalArmor() + GemData.PhysicalArmorBonus);
	}

	if (GemData.EnergyArmorBonus > 0.0f)
	{
		AttributeSet->SetEnergyArmor(AttributeSet->GetEnergyArmor() + GemData.EnergyArmorBonus);
	}

	if (GemData.MovementSpeedBonus > 0.0f)
	{
		AttributeSet->SetMovementSpeed(AttributeSet->GetMovementSpeed() + GemData.MovementSpeedBonus);
	}
}

void UProximusGemComponent::ApplyGemPassiveEffect(const FProximusGemData& GemData)
{
	// 패시브 효과는 AttributeSet에 영구적으로 적용되거나
	// 특정 조건에서 발동되도록 설정
	
	// TODO: Gem별 고유 패시브 효과 구현
	// 예: "체력 30% 이하일 때 방어력 +50%"
	// 예: "크리티컬 데미지 +20%"
	// 예: "공격 시 10% 확률로 적 둔화"
}

EGemTier UProximusGemComponent::GetGemTierFromLevel(int32 AttributeLevel) const
{
	if (AttributeLevel >= 25)
	{
		return EGemTier::Tier5;
	}
	else if (AttributeLevel >= 19)
	{
		return EGemTier::Tier4;
	}
	else if (AttributeLevel >= 13)
	{
		return EGemTier::Tier3;
	}
	else if (AttributeLevel >= 7)
	{
		return EGemTier::Tier2;
	}
	else
	{
		return EGemTier::Tier1;
	}
}

// =====================================================
// 복제 콜백
// =====================================================

void UProximusGemComponent::OnRep_ActiveGems()
{
	// TODO: UI 업데이트 델리게이트 브로드캐스트
	// TODO: Gem 활성화 이펙트 재생
}
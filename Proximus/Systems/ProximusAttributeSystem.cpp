// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusAttributeSystem.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Components/ProximusGoldComponent.h"
#include "Proximus/Components/ProximusGemComponent.h"
#include "Net/UnrealNetwork.h"

UProximusAttributeSystem::UProximusAttributeSystem()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	AttributePointCost = 1000.0f;
	OwnerPlayerState = nullptr;
	AttributeSet = nullptr;

	// 속성 정보 초기화
	AgilityInfo.AttributeType = EAttributeType::Agility;
	AgilityInfo.CurrentLevel = 0;
	AgilityInfo.Pips = 0;

	IntellectInfo.AttributeType = EAttributeType::Intellect;
	IntellectInfo.CurrentLevel = 0;
	IntellectInfo.Pips = 0;

	VitalityInfo.AttributeType = EAttributeType::Vitality;
	VitalityInfo.CurrentLevel = 0;
	VitalityInfo.Pips = 0;
}

void UProximusAttributeSystem::BeginPlay()
{
	Super::BeginPlay();

	// PlayerState 및 AttributeSet 참조 캐싱
	OwnerPlayerState = Cast<AProximusPlayerState>(GetOwner());
	if (OwnerPlayerState)
	{
		AttributeSet = OwnerPlayerState->GetAttributeSet();
	}
}

void UProximusAttributeSystem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UProximusAttributeSystem, AgilityInfo);
	DOREPLIFETIME(UProximusAttributeSystem, IntellectInfo);
	DOREPLIFETIME(UProximusAttributeSystem, VitalityInfo);
}

// =====================================================
// 속성 포인트 구매
// =====================================================

bool UProximusAttributeSystem::PurchaseAttributePoint(EAttributeType AttributeType)
{
	if (!GetOwner()->HasAuthority() || !OwnerPlayerState || !AttributeSet)
	{
		return false;
	}

	// 구매 가능 여부 체크
	if (!CanPurchaseAttributePoint(AttributeType))
	{
		return false;
	}

	// 골드 소비
	UProximusGoldComponent* GoldComp = OwnerPlayerState->FindComponentByClass<UProximusGoldComponent>();
	if (!GoldComp || !GoldComp->SpendGold(AttributePointCost))
	{
		// 골드 부족
		return false;
	}

	// 속성 레벨 증가
	int32 NewLevel = 0;
	switch (AttributeType)
	{
		case EAttributeType::Agility:
			AgilityInfo.CurrentLevel++;
			AgilityInfo.Pips++;
			NewLevel = AgilityInfo.CurrentLevel;
			break;

		case EAttributeType::Intellect:
			IntellectInfo.CurrentLevel++;
			IntellectInfo.Pips++;
			NewLevel = IntellectInfo.CurrentLevel;
			break;

		case EAttributeType::Vitality:
			VitalityInfo.CurrentLevel++;
			VitalityInfo.Pips++;
			NewLevel = VitalityInfo.CurrentLevel;
			break;
	}

	// 스탯 보너스 적용
	ApplyAttributeBonus(AttributeType, NewLevel);

	// Gem 활성화 체크 (특별 레벨: 1, 7, 13, 19, 25)
	if (IsSpecialLevel(NewLevel))
	{
		// GemComponent가 있으면 Gem 활성화 체크
		if (OwnerPlayerState)
		{
			if (UProximusGemComponent* GemComp = OwnerPlayerState->FindComponentByClass<UProximusGemComponent>())
			{
				GemComp->CheckAndActivateGems();
			}
		}
	}

	// TODO: 속성 구매 이벤트 브로드캐스트
	// OnAttributePurchased.Broadcast(AttributeType, NewLevel);

	// TODO: 구매 사운드/이펙트
	// TODO: UI 업데이트 알림

	return true;
}

bool UProximusAttributeSystem::CanPurchaseAttributePoint(EAttributeType AttributeType) const
{
	if (!OwnerPlayerState)
	{
		return false;
	}

	// 골드 체크
	UProximusGoldComponent* GoldComp = OwnerPlayerState->FindComponentByClass<UProximusGoldComponent>();
	if (!GoldComp || GoldComp->GetCurrentGold() < AttributePointCost)
	{
		return false;
	}

	// 최대 레벨 체크 (Paragon은 25까지)
	int32 CurrentLevel = GetAttributeLevel(AttributeType);
	if (CurrentLevel >= 25)
	{
		return false;
	}

	return true;
}

// =====================================================
// 속성 정보 조회
// =====================================================

int32 UProximusAttributeSystem::GetAttributeLevel(EAttributeType AttributeType) const
{
	switch (AttributeType)
	{
		case EAttributeType::Agility:
			return AgilityInfo.CurrentLevel;

		case EAttributeType::Intellect:
			return IntellectInfo.CurrentLevel;

		case EAttributeType::Vitality:
			return VitalityInfo.CurrentLevel;
	}

	return 0;
}

int32 UProximusAttributeSystem::GetAttributePips(EAttributeType AttributeType) const
{
	switch (AttributeType)
	{
		case EAttributeType::Agility:
			return AgilityInfo.Pips;

		case EAttributeType::Intellect:
			return IntellectInfo.Pips;

		case EAttributeType::Vitality:
			return VitalityInfo.Pips;
	}

	return 0;
}

TArray<FAttributePointInfo> UProximusAttributeSystem::GetAllAttributeInfo() const
{
	TArray<FAttributePointInfo> Result;
	Result.Add(AgilityInfo);
	Result.Add(IntellectInfo);
	Result.Add(VitalityInfo);
	return Result;
}

int32 UProximusAttributeSystem::GetTotalAttributePoints() const
{
	return AgilityInfo.CurrentLevel + IntellectInfo.CurrentLevel + VitalityInfo.CurrentLevel;
}

bool UProximusAttributeSystem::IsSpecialLevel(int32 Level)
{
	// Paragon 특별 레벨: 1, 7, 13, 19, 25
	return (Level == 1 || Level == 7 || Level == 13 || Level == 19 || Level == 25);
}

// =====================================================
// 속성 보너스 적용
// =====================================================

void UProximusAttributeSystem::ApplyAttributeBonus(EAttributeType AttributeType, int32 NewLevel)
{
	if (!AttributeSet || !AttributeBonusTable)
	{
		return;
	}

	// 특별 레벨 여부 체크
	bool bIsSpecialLevel = IsSpecialLevel(NewLevel);

	// 보너스 데이터 가져오기
	FProximusAttributeBonusData* BonusData = GetAttributeBonusData(AttributeType, NewLevel, bIsSpecialLevel);
	if (!BonusData)
	{
		return;
	}

	// 스탯 증가 적용
	if (BonusData->HealthBonus > 0.0f)
	{
		AttributeSet->SetMaxHealth(AttributeSet->GetMaxHealth() + BonusData->HealthBonus);
	}

	if (BonusData->ManaBonus > 0.0f)
	{
		AttributeSet->SetMaxMana(AttributeSet->GetMaxMana() + BonusData->ManaBonus);
	}

	if (BonusData->PhysicalDamageBonus > 0.0f)
	{
		AttributeSet->SetPhysicalDamage(AttributeSet->GetPhysicalDamage() + BonusData->PhysicalDamageBonus);
	}

	if (BonusData->EnergyDamageBonus > 0.0f)
	{
		AttributeSet->SetEnergyDamage(AttributeSet->GetEnergyDamage() + BonusData->EnergyDamageBonus);
	}

	if (BonusData->AttackSpeedBonus > 0.0f)
	{
		AttributeSet->SetAttackSpeed(AttributeSet->GetAttackSpeed() + BonusData->AttackSpeedBonus);
	}

	if (BonusData->PhysicalArmorBonus > 0.0f)
	{
		AttributeSet->SetPhysicalArmor(AttributeSet->GetPhysicalArmor() + BonusData->PhysicalArmorBonus);
	}

	if (BonusData->EnergyArmorBonus > 0.0f)
	{
		AttributeSet->SetEnergyArmor(AttributeSet->GetEnergyArmor() + BonusData->EnergyArmorBonus);
	}

	if (BonusData->HealthRegenBonus > 0.0f)
	{
		AttributeSet->SetHealthRegen(AttributeSet->GetHealthRegen() + BonusData->HealthRegenBonus);
	}

	if (BonusData->ManaRegenBonus > 0.0f)
	{
		AttributeSet->SetManaRegen(AttributeSet->GetManaRegen() + BonusData->ManaRegenBonus);
	}

	if (BonusData->CooldownReductionBonus > 0.0f)
	{
		AttributeSet->SetCooldownReduction(AttributeSet->GetCooldownReduction() + BonusData->CooldownReductionBonus);
	}

	// 특별 레벨 알림
	if (bIsSpecialLevel)
	{
		// TODO: 특별 레벨 달성 알림 (UI)
		// 예: "Agility 레벨 7 달성! 추가 보너스 획득!"
	}
}

FProximusAttributeBonusData* UProximusAttributeSystem::GetAttributeBonusData(EAttributeType AttributeType, int32 Level, bool bIsSpecialLevel)
{
	if (!AttributeBonusTable)
	{
		return nullptr;
	}

	// Row Name 생성
	FName RowName;
	FString AttributeName;

	switch (AttributeType)
	{
		case EAttributeType::Agility:
			AttributeName = TEXT("Agility");
			break;

		case EAttributeType::Intellect:
			AttributeName = TEXT("Intellect");
			break;

		case EAttributeType::Vitality:
			AttributeName = TEXT("Vitality");
			break;
	}

	// 특별 레벨이면 레벨 번호 포함
	if (bIsSpecialLevel)
	{
		RowName = FName(*FString::Printf(TEXT("%s_%d"), *AttributeName, Level));
	}
	else
	{
		// 일반 레벨은 "Agility_Normal" 같은 형식
		RowName = FName(*FString::Printf(TEXT("%s_Normal"), *AttributeName));
	}

	// DataTable에서 데이터 가져오기
	FProximusAttributeBonusData* BonusData = AttributeBonusTable->FindRow<FProximusAttributeBonusData>(RowName, TEXT(""));
	return BonusData;
}

// =====================================================
// 복제 콜백
// =====================================================

void UProximusAttributeSystem::OnRep_AgilityInfo()
{
	// TODO: UI 업데이트 델리게이트 브로드캐스트
	// TODO: 속성 증가 이펙트 재생
}

void UProximusAttributeSystem::OnRep_IntellectInfo()
{
	// TODO: UI 업데이트 델리게이트 브로드캐스트
	// TODO: 속성 증가 이펙트 재생
}

void UProximusAttributeSystem::OnRep_VitalityInfo()
{
	// TODO: UI 업데이트 델리게이트 브로드캐스트
	// TODO: 속성 증가 이펙트 재생
}
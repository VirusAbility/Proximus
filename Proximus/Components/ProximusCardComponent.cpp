// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusCardComponent.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Systems/ProximusAttributeSystem.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

UProximusCardComponent::UProximusCardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	MaxCardSlots = 6;
	OwnerPlayerState = nullptr;
	AttributeSet = nullptr;
	AttributeSystem = nullptr;

	// 슬롯 초기화
	EquippedCards.SetNum(MaxCardSlots);
	ActiveCardCooldowns.SetNum(MaxCardSlots);
	
	for (int32 i = 0; i < MaxCardSlots; i++)
	{
		EquippedCards[i].SlotIndex = i;
		ActiveCardCooldowns[i] = 0.0f;
	}
}

void UProximusCardComponent::BeginPlay()
{
	Super::BeginPlay();

	// PlayerState 참조 캐싱
	OwnerPlayerState = Cast<AProximusPlayerState>(GetOwner());
	if (OwnerPlayerState)
	{
		AttributeSet = OwnerPlayerState->GetAttributeSet();
		AttributeSystem = OwnerPlayerState->FindComponentByClass<UProximusAttributeSystem>();
	}
}

void UProximusCardComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UProximusCardComponent, CurrentDeck);
	DOREPLIFETIME(UProximusCardComponent, EquippedCards);
	DOREPLIFETIME(UProximusCardComponent, ActiveCardCooldowns);
}

// =====================================================
// 덱 관리
// =====================================================

void UProximusCardComponent::SetDeck(const FProximusDeckInfo& NewDeck)
{
	if (GetOwner()->HasAuthority())
	{
		CurrentDeck = NewDeck;
		// TODO: 덱 설정 이벤트 브로드캐스트
	}
}

bool UProximusCardComponent::IsDeckContainsCard(FName CardID) const
{
	return CurrentDeck.CardIDs.Contains(CardID);
}

// =====================================================
// 카드 장착/해제
// =====================================================

bool UProximusCardComponent::EquipCard(FName CardID, int32 SlotIndex)
{
	if (!GetOwner()->HasAuthority() || !AttributeSet || !AttributeSystem)
	{
		return false;
	}

	// 슬롯 인덱스 유효성 체크
	if (SlotIndex < 0 || SlotIndex >= MaxCardSlots)
	{
		return false;
	}

	// 장착 가능 여부 체크
	if (!CanEquipCard(CardID, SlotIndex))
	{
		return false;
	}

	// 카드 데이터 가져오기
	FProximusCardData* CardData = GetCardData(CardID);
	if (!CardData)
	{
		return false;
	}

	// 이미 장착된 카드가 있으면 먼저 해제
	if (EquippedCards[SlotIndex].CardID != NAME_None)
	{
		UnequipCard(SlotIndex);
	}

	// Pip 소비
	if (!AttributeSystem)
	{
		return false;
	}

	// Affinity에 따라 해당 속성의 Pip 소비
	// TODO: AttributeSystem에 Pip 소비 함수 추가 필요
	// 현재는 임시로 구현
	int32 CurrentPips = 0;
	switch (CardData->Affinity)
	{
		case ECardAffinity::Agility:
			CurrentPips = AttributeSystem->GetAttributePips(EAttributeType::Agility);
			break;
		case ECardAffinity::Intellect:
			CurrentPips = AttributeSystem->GetAttributePips(EAttributeType::Intellect);
			break;
		case ECardAffinity::Vitality:
			CurrentPips = AttributeSystem->GetAttributePips(EAttributeType::Vitality);
			break;
		case ECardAffinity::Universal:
			// Universal은 모든 속성의 Pip 합산
			CurrentPips = AttributeSystem->GetAttributePips(EAttributeType::Agility) +
						  AttributeSystem->GetAttributePips(EAttributeType::Intellect) +
						  AttributeSystem->GetAttributePips(EAttributeType::Vitality);
			break;
	}

	if (CurrentPips < CardData->RequiredPips)
	{
		// Pip 부족
		return false;
	}

	// 카드 장착
	EquippedCards[SlotIndex].CardID = CardID;
	EquippedCards[SlotIndex].SlotIndex = SlotIndex;
	EquippedCards[SlotIndex].CardData = *CardData;

	// 카드 효과 적용
	ApplyCardEffects(*CardData);

	// TODO: 카드 장착 이벤트 브로드캐스트
	// OnCardEquipped.Broadcast(CardID, SlotIndex);

	// TODO: 카드 장착 사운드/이펙트

	return true;
}

bool UProximusCardComponent::UnequipCard(int32 SlotIndex)
{
	if (!GetOwner()->HasAuthority() || !AttributeSet)
	{
		return false;
	}

	// 슬롯 인덱스 유효성 체크
	if (SlotIndex < 0 || SlotIndex >= MaxCardSlots)
	{
		return false;
	}

	// 장착된 카드가 없으면 실패
	if (EquippedCards[SlotIndex].CardID == NAME_None)
	{
		return false;
	}

	// 카드 효과 제거
	RemoveCardEffects(EquippedCards[SlotIndex].CardData);

	// Pip 환불 (카드 제거 시 Pip은 환불됨 - Paragon 시스템)
	// TODO: Pip 환불 로직

	// 슬롯 초기화
	EquippedCards[SlotIndex].CardID = NAME_None;
	EquippedCards[SlotIndex].CardData = FProximusCardData();

	// TODO: 카드 해제 이벤트 브로드캐스트
	// OnCardUnequipped.Broadcast(SlotIndex);

	return true;
}

bool UProximusCardComponent::CanEquipCard(FName CardID, int32 SlotIndex) const
{
	// 슬롯 유효성
	if (SlotIndex < 0 || SlotIndex >= MaxCardSlots)
	{
		return false;
	}

	// 덱에 카드가 있는지 체크
	if (!IsDeckContainsCard(CardID))
	{
		return false;
	}

	// 카드 데이터 가져오기
	FProximusCardData* CardData = GetCardData(CardID);
	if (!CardData)
	{
		return false;
	}

	// Pip 체크
	if (!HasEnoughPips(*CardData))
	{
		return false;
	}

	// 속성 레벨 체크
	if (!HasRequiredAttributeLevel(*CardData))
	{
		return false;
	}

	return true;
}

FEquippedCardInfo UProximusCardComponent::GetEquippedCard(int32 SlotIndex) const
{
	if (SlotIndex >= 0 && SlotIndex < MaxCardSlots)
	{
		return EquippedCards[SlotIndex];
	}
	return FEquippedCardInfo();
}

TArray<FEquippedCardInfo> UProximusCardComponent::GetAllEquippedCards() const
{
	TArray<FEquippedCardInfo> Result;
	
	for (const FEquippedCardInfo& CardInfo : EquippedCards)
	{
		if (CardInfo.CardID != NAME_None)
		{
			Result.Add(CardInfo);
		}
	}
	
	return Result;
}

int32 UProximusCardComponent::GetEquippedCardCount() const
{
	int32 Count = 0;
	
	for (const FEquippedCardInfo& CardInfo : EquippedCards)
	{
		if (CardInfo.CardID != NAME_None)
		{
			Count++;
		}
	}
	
	return Count;
}

// =====================================================
// 액티브 카드
// =====================================================

bool UProximusCardComponent::UseActiveCard(int32 SlotIndex)
{
	if (!GetOwner()->HasAuthority() || !AttributeSet)
	{
		return false;
	}

	// 슬롯 유효성
	if (SlotIndex < 0 || SlotIndex >= MaxCardSlots)
	{
		return false;
	}

	// 장착된 카드가 있는지 체크
	if (EquippedCards[SlotIndex].CardID == NAME_None)
	{
		return false;
	}

	// 액티브 카드인지 체크
	const FProximusCardData& CardData = EquippedCards[SlotIndex].CardData;
	if (CardData.CardType != ECardType::Active)
	{
		return false;
	}

	// 쿨다운 체크
	if (IsActiveCardOnCooldown(SlotIndex))
	{
		return false;
	}

	// 마나 체크
	if (AttributeSet->GetMana() < CardData.ManaCost)
	{
		return false;
	}

	// 마나 소비
	AttributeSet->SetMana(AttributeSet->GetMana() - CardData.ManaCost);

	// 쿨다운 시작
	StartActiveCardCooldown(SlotIndex, CardData.Cooldown);

	// TODO: 액티브 카드 효과 실행
	// TODO: 액티브 카드 사용 이벤트 브로드캐스트
	// OnActiveCardUsed.Broadcast(CardData.CardID, SlotIndex);

	// TODO: 액티브 카드 이펙트/사운드

	return true;
}

bool UProximusCardComponent::IsActiveCardOnCooldown(int32 SlotIndex) const
{
	if (SlotIndex >= 0 && SlotIndex < MaxCardSlots)
	{
		float CurrentTime = GetWorld()->GetTimeSeconds();
		return CurrentTime < ActiveCardCooldowns[SlotIndex];
	}
	return false;
}

float UProximusCardComponent::GetActiveCardCooldownRemaining(int32 SlotIndex) const
{
	if (SlotIndex >= 0 && SlotIndex < MaxCardSlots)
	{
		float CurrentTime = GetWorld()->GetTimeSeconds();
		float Remaining = ActiveCardCooldowns[SlotIndex] - CurrentTime;
		return FMath::Max(0.0f, Remaining);
	}
	return 0.0f;
}

void UProximusCardComponent::StartActiveCardCooldown(int32 SlotIndex, float Cooldown)
{
	if (SlotIndex >= 0 && SlotIndex < MaxCardSlots)
	{
		float CurrentTime = GetWorld()->GetTimeSeconds();
		ActiveCardCooldowns[SlotIndex] = CurrentTime + Cooldown;
	}
}

// =====================================================
// 헬퍼 함수
// =====================================================

FProximusCardData* UProximusCardComponent::GetCardData(FName CardID) const
{
	if (!CardDataTable)
	{
		return nullptr;
	}

	return CardDataTable->FindRow<FProximusCardData>(CardID, TEXT(""));
}

void UProximusCardComponent::ApplyCardEffects(const FProximusCardData& CardData)
{
	if (!AttributeSet)
	{
		return;
	}

	// 스탯 증가 적용
	if (CardData.MaxHealthBonus > 0.0f)
	{
		AttributeSet->SetMaxHealth(AttributeSet->GetMaxHealth() + CardData.MaxHealthBonus);
	}

	if (CardData.MaxManaBonus > 0.0f)
	{
		AttributeSet->SetMaxMana(AttributeSet->GetMaxMana() + CardData.MaxManaBonus);
	}

	if (CardData.HealthRegenBonus > 0.0f)
	{
		AttributeSet->SetHealthRegen(AttributeSet->GetHealthRegen() + CardData.HealthRegenBonus);
	}

	if (CardData.ManaRegenBonus > 0.0f)
	{
		AttributeSet->SetManaRegen(AttributeSet->GetManaRegen() + CardData.ManaRegenBonus);
	}

	if (CardData.PhysicalDamageBonus > 0.0f)
	{
		AttributeSet->SetPhysicalDamage(AttributeSet->GetPhysicalDamage() + CardData.PhysicalDamageBonus);
	}

	if (CardData.EnergyDamageBonus > 0.0f)
	{
		AttributeSet->SetEnergyDamage(AttributeSet->GetEnergyDamage() + CardData.EnergyDamageBonus);
	}

	if (CardData.AttackSpeedBonus > 0.0f)
	{
		AttributeSet->SetAttackSpeed(AttributeSet->GetAttackSpeed() + CardData.AttackSpeedBonus);
	}

	if (CardData.CriticalChanceBonus > 0.0f)
	{
		AttributeSet->SetCriticalChance(AttributeSet->GetCriticalChance() + CardData.CriticalChanceBonus);
	}

	if (CardData.CriticalBonusBonus > 0.0f)
	{
		AttributeSet->SetCriticalBonus(AttributeSet->GetCriticalBonus() + CardData.CriticalBonusBonus);
	}

	if (CardData.PhysicalArmorBonus > 0.0f)
	{
		AttributeSet->SetPhysicalArmor(AttributeSet->GetPhysicalArmor() + CardData.PhysicalArmorBonus);
	}

	if (CardData.EnergyArmorBonus > 0.0f)
	{
		AttributeSet->SetEnergyArmor(AttributeSet->GetEnergyArmor() + CardData.EnergyArmorBonus);
	}

	if (CardData.PhysicalPenetrationBonus > 0.0f)
	{
		AttributeSet->SetPhysicalPenetration(AttributeSet->GetPhysicalPenetration() + CardData.PhysicalPenetrationBonus);
	}

	if (CardData.EnergyPenetrationBonus > 0.0f)
	{
		AttributeSet->SetEnergyPenetration(AttributeSet->GetEnergyPenetration() + CardData.EnergyPenetrationBonus);
	}

	if (CardData.LifestealBonus > 0.0f)
	{
		AttributeSet->SetLifesteal(AttributeSet->GetLifesteal() + CardData.LifestealBonus);
	}

	if (CardData.CooldownReductionBonus > 0.0f)
	{
		AttributeSet->SetCooldownReduction(AttributeSet->GetCooldownReduction() + CardData.CooldownReductionBonus);
	}

	if (CardData.MovementSpeedBonus > 0.0f)
	{
		AttributeSet->SetMovementSpeed(AttributeSet->GetMovementSpeed() + CardData.MovementSpeedBonus);
	}
}

void UProximusCardComponent::RemoveCardEffects(const FProximusCardData& CardData)
{
	if (!AttributeSet)
	{
		return;
	}

	// 스탯 감소 적용 (장착 시 증가한 만큼 감소)
	if (CardData.MaxHealthBonus > 0.0f)
	{
		AttributeSet->SetMaxHealth(AttributeSet->GetMaxHealth() - CardData.MaxHealthBonus);
	}

	if (CardData.MaxManaBonus > 0.0f)
	{
		AttributeSet->SetMaxMana(AttributeSet->GetMaxMana() - CardData.MaxManaBonus);
	}

	if (CardData.HealthRegenBonus > 0.0f)
	{
		AttributeSet->SetHealthRegen(AttributeSet->GetHealthRegen() - CardData.HealthRegenBonus);
	}

	if (CardData.ManaRegenBonus > 0.0f)
	{
		AttributeSet->SetManaRegen(AttributeSet->GetManaRegen() - CardData.ManaRegenBonus);
	}

	if (CardData.PhysicalDamageBonus > 0.0f)
	{
		AttributeSet->SetPhysicalDamage(AttributeSet->GetPhysicalDamage() - CardData.PhysicalDamageBonus);
	}

	if (CardData.EnergyDamageBonus > 0.0f)
	{
		AttributeSet->SetEnergyDamage(AttributeSet->GetEnergyDamage() - CardData.EnergyDamageBonus);
	}

	if (CardData.AttackSpeedBonus > 0.0f)
	{
		AttributeSet->SetAttackSpeed(AttributeSet->GetAttackSpeed() - CardData.AttackSpeedBonus);
	}

	if (CardData.CriticalChanceBonus > 0.0f)
	{
		AttributeSet->SetCriticalChance(AttributeSet->GetCriticalChance() - CardData.CriticalChanceBonus);
	}

	if (CardData.CriticalBonusBonus > 0.0f)
	{
		AttributeSet->SetCriticalBonus(AttributeSet->GetCriticalBonus() - CardData.CriticalBonusBonus);
	}

	if (CardData.PhysicalArmorBonus > 0.0f)
	{
		AttributeSet->SetPhysicalArmor(AttributeSet->GetPhysicalArmor() - CardData.PhysicalArmorBonus);
	}

	if (CardData.EnergyArmorBonus > 0.0f)
	{
		AttributeSet->SetEnergyArmor(AttributeSet->GetEnergyArmor() - CardData.EnergyArmorBonus);
	}

	if (CardData.PhysicalPenetrationBonus > 0.0f)
	{
		AttributeSet->SetPhysicalPenetration(AttributeSet->GetPhysicalPenetration() - CardData.PhysicalPenetrationBonus);
	}

	if (CardData.EnergyPenetrationBonus > 0.0f)
	{
		AttributeSet->SetEnergyPenetration(AttributeSet->GetEnergyPenetration() - CardData.EnergyPenetrationBonus);
	}

	if (CardData.LifestealBonus > 0.0f)
	{
		AttributeSet->SetLifesteal(AttributeSet->GetLifesteal() - CardData.LifestealBonus);
	}

	if (CardData.CooldownReductionBonus > 0.0f)
	{
		AttributeSet->SetCooldownReduction(AttributeSet->GetCooldownReduction() - CardData.CooldownReductionBonus);
	}

	if (CardData.MovementSpeedBonus > 0.0f)
	{
		AttributeSet->SetMovementSpeed(AttributeSet->GetMovementSpeed() - CardData.MovementSpeedBonus);
	}
}

bool UProximusCardComponent::HasEnoughPips(const FProximusCardData& CardData) const
{
	if (!AttributeSystem)
	{
		return false;
	}

	int32 AvailablePips = 0;

	switch (CardData.Affinity)
	{
		case ECardAffinity::Agility:
			AvailablePips = AttributeSystem->GetAttributePips(EAttributeType::Agility);
			break;

		case ECardAffinity::Intellect:
			AvailablePips = AttributeSystem->GetAttributePips(EAttributeType::Intellect);
			break;

		case ECardAffinity::Vitality:
			AvailablePips = AttributeSystem->GetAttributePips(EAttributeType::Vitality);
			break;

		case ECardAffinity::Universal:
			// Universal은 모든 속성의 Pip 합산
			AvailablePips = AttributeSystem->GetAttributePips(EAttributeType::Agility) +
							AttributeSystem->GetAttributePips(EAttributeType::Intellect) +
							AttributeSystem->GetAttributePips(EAttributeType::Vitality);
			break;
	}

	return AvailablePips >= CardData.RequiredPips;
}

bool UProximusCardComponent::HasRequiredAttributeLevel(const FProximusCardData& CardData) const
{
	if (!AttributeSystem || CardData.RequiredAttributeLevel <= 0)
	{
		return true;
	}

	int32 AttributeLevel = 0;

	switch (CardData.Affinity)
	{
		case ECardAffinity::Agility:
			AttributeLevel = AttributeSystem->GetAttributeLevel(EAttributeType::Agility);
			break;

		case ECardAffinity::Intellect:
			AttributeLevel = AttributeSystem->GetAttributeLevel(EAttributeType::Intellect);
			break;

		case ECardAffinity::Vitality:
			AttributeLevel = AttributeSystem->GetAttributeLevel(EAttributeType::Vitality);
			break;

		case ECardAffinity::Universal:
			// Universal은 모든 속성 중 하나라도 만족하면 됨
			return AttributeSystem->GetAttributeLevel(EAttributeType::Agility) >= CardData.RequiredAttributeLevel ||
				   AttributeSystem->GetAttributeLevel(EAttributeType::Intellect) >= CardData.RequiredAttributeLevel ||
				   AttributeSystem->GetAttributeLevel(EAttributeType::Vitality) >= CardData.RequiredAttributeLevel;
	}

	return AttributeLevel >= CardData.RequiredAttributeLevel;
}

// =====================================================
// 복제 콜백
// =====================================================

void UProximusCardComponent::OnRep_EquippedCards()
{
	// TODO: UI 업데이트 델리게이트 브로드캐스트
	// TODO: 카드 장착 이펙트 재생
}
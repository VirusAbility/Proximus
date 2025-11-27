// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Proximus/Systems/ProximusCardSystem.h"
#include "ProximusCardComponent.generated.h"

class UDataTable;
class AProximusPlayerState;
class UProximusAttributeSet;
class UProximusAttributeSystem;

/**
 * 카드 관리 컴포넌트
 * PlayerState에 부착하여 사용
 * 
 * 기능:
 * - 덱 관리 (최대 40장)
 * - 카드 장착/해제 (최대 6개 슬롯)
 * - 카드 효과 적용/제거
 * - Pip 소비 및 환불
 * - 액티브 카드 쿨다운 관리
 * 
 * TODO:
 * - 카드 업그레이드 시스템
 * - 액티브 카드 사용 로직
 * - 카드 조합 시스템
 * - 카드 효과 애니메이션
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROXIMUS_API UProximusCardComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusCardComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// =====================================================
	// 덱 관리
	// =====================================================

	// 현재 덱 설정
	UFUNCTION(BlueprintCallable, Category = "Proximus|Card")
	void SetDeck(const FProximusDeckInfo& NewDeck);

	// 현재 덱 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	FProximusDeckInfo GetCurrentDeck() const { return CurrentDeck; }

	// 덱에 카드가 있는지 체크
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	bool IsDeckContainsCard(FName CardID) const;

	// =====================================================
	// 카드 장착/해제
	// =====================================================

	// 카드 장착 (Pip 소비)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Card")
	bool EquipCard(FName CardID, int32 SlotIndex);

	// 카드 해제 (Pip 환불)
	UFUNCTION(BlueprintCallable, Category = "Proximus|Card")
	bool UnequipCard(int32 SlotIndex);

	// 카드 장착 가능 여부 체크
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	bool CanEquipCard(FName CardID, int32 SlotIndex) const;

	// 특정 슬롯에 장착된 카드 정보
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	FEquippedCardInfo GetEquippedCard(int32 SlotIndex) const;

	// 모든 장착된 카드 정보
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	TArray<FEquippedCardInfo> GetAllEquippedCards() const;

	// 장착된 카드 수
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	int32 GetEquippedCardCount() const;

	// =====================================================
	// 액티브 카드
	// =====================================================

	// 액티브 카드 사용
	UFUNCTION(BlueprintCallable, Category = "Proximus|Card")
	bool UseActiveCard(int32 SlotIndex);

	// 액티브 카드 쿨다운 체크
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	bool IsActiveCardOnCooldown(int32 SlotIndex) const;

	// 액티브 카드 남은 쿨다운
	UFUNCTION(BlueprintPure, Category = "Proximus|Card")
	float GetActiveCardCooldownRemaining(int32 SlotIndex) const;

	// =====================================================
	// DataTable 참조
	// =====================================================

	// 카드 데이터 DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* CardDataTable;

protected:
	// 카드 데이터 가져오기
	FProximusCardData* GetCardData(FName CardID) const;

	// 카드 효과 적용
	void ApplyCardEffects(const FProximusCardData& CardData);

	// 카드 효과 제거
	void RemoveCardEffects(const FProximusCardData& CardData);

	// 필요 Pip 체크
	bool HasEnoughPips(const FProximusCardData& CardData) const;

	// 필요 속성 레벨 체크
	bool HasRequiredAttributeLevel(const FProximusCardData& CardData) const;

	// 액티브 카드 쿨다운 시작
	void StartActiveCardCooldown(int32 SlotIndex, float Cooldown);

	// 최대 카드 슬롯 수 (6개)
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	int32 MaxCardSlots;

	// 현재 덱
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Card")
	FProximusDeckInfo CurrentDeck;

	// 장착된 카드 정보 (슬롯별)
	UPROPERTY(ReplicatedUsing = OnRep_EquippedCards, BlueprintReadOnly, Category = "Proximus|Card")
	TArray<FEquippedCardInfo> EquippedCards;

	// 액티브 카드 쿨다운 종료 시간 (슬롯별)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Card")
	TArray<float> ActiveCardCooldowns;

	// PlayerState 참조 캐싱
	UPROPERTY()
	AProximusPlayerState* OwnerPlayerState;

	UPROPERTY()
	UProximusAttributeSet* AttributeSet;

	UPROPERTY()
	UProximusAttributeSystem* AttributeSystem;

	// =====================================================
	// 복제 콜백
	// =====================================================

	UFUNCTION()
	void OnRep_EquippedCards();

public:
	// =====================================================
	// 델리게이트
	// TODO: 블루프린트에서 바인딩 가능하도록 구현
	// =====================================================

	// 카드 장착 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCardEquipped, FName, CardID, int32, SlotIndex);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnCardEquipped OnCardEquipped;

	// 카드 해제 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardUnequipped, int32, SlotIndex);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnCardUnequipped OnCardUnequipped;

	// 액티브 카드 사용 이벤트
	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnActiveCardUsed, FName, CardID, int32, SlotIndex);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnActiveCardUsed OnActiveCardUsed;
};
// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "ProximusPlayerState.generated.h"

class UAbilitySystemComponent;
class UProximusAttributeSet;

/**
 * Proximus의 PlayerState
 * AbilitySystemComponent의 Owner Actor 역할
 * 
 * TODO: 추가 구현 필요 사항
 * - Hero 선택 정보 저장
 * - 팀 정보 관리 (팀 1 vs 팀 2)
 * - 킬/데스/어시스트 통계
 * - 덱(Deck) 정보 저장 및 복제
 * - 스킬 레벨 정보 저장
 * - Amber(골드) 획득/사용 로그
 * - 매치 통계 (CS, 타워 파괴 수 등)
 */
UCLASS()
class PROXIMUS_API AProximusPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AProximusPlayerState();

	// 네트워크 복제 설정
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IAbilitySystemInterface 구현
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// AttributeSet 접근자
	UProximusAttributeSet* GetAttributeSet() const { return AttributeSet; }

	// =====================================================
	// 팀 관리
	// TODO: GameState에서 팀 정보 동기화
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|Team")
	int32 GetTeamId() const { return TeamId; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Team")
	void SetTeamId(int32 NewTeamId);

	// =====================================================
	// Hero 정보
	// TODO: Hero 선택/변경 시스템 구현
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|Hero")
	TSubclassOf<class AProximusHeroBase> GetSelectedHeroClass() const { return SelectedHeroClass; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Hero")
	void SetSelectedHeroClass(TSubclassOf<class AProximusHeroBase> HeroClass);

	// =====================================================
	// 전투 통계
	// TODO: 킬/데스/어시스트 이벤트 처리
	// TODO: UI에 실시간 업데이트
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	int32 GetKills() const { return Kills; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	int32 GetDeaths() const { return Deaths; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	int32 GetAssists() const { return Assists; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	void AddKill();

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	void AddDeath();

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	void AddAssist();

	// =====================================================
	// Amber (골드) 시스템
	// TODO: 미니언 처치, 타워 파괴 등에서 획득
	// TODO: 카드 구매 시 차감
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|Economy")
	float GetAmber() const { return Amber; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Economy")
	void AddAmber(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Proximus|Economy")
	bool SpendAmber(float Amount);

//protected:
	virtual void BeginPlay() override;

	// =====================================================
	// 컴포넌트
	// =====================================================

	// 경험치 관리 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Components")
	class UProximusExperienceComponent* ExperienceComponent;

	// 골드 관리 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Components")
	class UProximusGoldComponent* GoldComponent;

	// 속성 포인트 시스템 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Components")
	class UProximusAttributeSystem* AttributeSystem;

	// 카드 시스템 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Components")
	class UProximusCardComponent* CardComponent;

	// Gem 시스템 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Components")
	class UProximusGemComponent* GemComponent;

	// =====================================================
	// Ability System Component (Owner)
	// =====================================================

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Abilities", Replicated)
	UAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proximus|Abilities", Replicated)
	UProximusAttributeSet* AttributeSet;

	// =====================================================
	// 팀 정보
	// =====================================================

	// 팀 ID (1 = 블루팀, 2 = 레드팀)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	int32 TeamId;

	// =====================================================
	// Hero 정보
	// =====================================================

	// 선택한 Hero 클래스
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Hero")
	TSubclassOf<class AProximusHeroBase> SelectedHeroClass;

	// =====================================================
	// 전투 통계
	// =====================================================

	UPROPERTY(ReplicatedUsing = OnRep_Kills, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 Kills;

	UPROPERTY(ReplicatedUsing = OnRep_Deaths, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 Deaths;

	UPROPERTY(ReplicatedUsing = OnRep_Assists, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 Assists;

	// 미니언 처치 수 (Creep Score)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 CreepScore;

	// 타워 파괴 수
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 TowerDestroys;

	// =====================================================
	// 경제 시스템
	// =====================================================

	// 보유 Amber (골드)
	UPROPERTY(ReplicatedUsing = OnRep_Amber, BlueprintReadOnly, Category = "Proximus|Economy")
	float Amber;

	// TODO: 덱(Deck) 정보
	// UPROPERTY(Replicated)
	// FProximusDeckInfo DeckInfo;

	// =====================================================
	// 복제 콜백 함수들
	// =====================================================

	UFUNCTION()
	void OnRep_Kills();

	UFUNCTION()
	void OnRep_Deaths();

	UFUNCTION()
	void OnRep_Assists();

	UFUNCTION()
	void OnRep_Amber();
};
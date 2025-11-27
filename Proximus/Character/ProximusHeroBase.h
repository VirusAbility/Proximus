// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "ProximusHeroBase.generated.h"

class UAbilitySystemComponent;
class UProximusAttributeSet;
class UGameplayAbility;
class UGameplayEffect;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * Hero 역할 (Role) Enum
 */
UENUM(BlueprintType)
enum class EHeroRole : uint8
{
	Carry		UMETA(DisplayName = "Carry (ADC)"),		// 원거리 물리 딜러
	Caster		UMETA(DisplayName = "Caster (Mage)"),	// 마법 딜러
	Fighter		UMETA(DisplayName = "Fighter (Bruiser)"),	// 근접 전사
	Support		UMETA(DisplayName = "Support"),			// 서포터/힐러
	Tank		UMETA(DisplayName = "Tank")				// 탱커
};

/**
 * Proximus Hero의 기본 클래스
 * AbilitySystemComponent의 Avatar Actor 역할
 * 
 * TODO: 추가 구현 필요 사항
 * - 기본 공격 시스템 (Gameplay Ability로 구현)
 * - 스킬 시스템 (Q, E, R, RMB)
 * - 스킬 레벨업 로직
 * - 애니메이션 연동 (Ability Task 사용)
 * - 이펙트/사운드 재생 (Gameplay Cue 사용)
 * - 카메라 시스템
 * - 미니맵 아이콘
 * - 죽음/리스폰 처리
 * - 팀 컬러 적용 (머티리얼 파라미터)
 * - Hero별 고유 능력 구현
 */
UCLASS()
class PROXIMUS_API AProximusHeroBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AProximusHeroBase();

	// 네트워크 복제 설정
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 기본 함수 오버라이드
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// Controller 빙의 시 호출 (서버)
	virtual void PossessedBy(AController* NewController) override;

	// PlayerState 복제 시 호출 (클라이언트)
	virtual void OnRep_PlayerState() override;

	// IAbilitySystemInterface 구현
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// AttributeSet 접근자
	UProximusAttributeSet* GetAttributeSet() const { return AttributeSet; }

	// =====================================================
	// Hero 정보
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|Hero")
	FText GetHeroName() const { return HeroName; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Hero")
	EHeroRole GetHeroRole() const { return HeroRole; }

	// =====================================================
	// Ability System 초기화
	// TODO: DataTable에서 Hero별 기본 어빌리티/이펙트 로드
	// =====================================================

//protected:
	// AbilitySystem 초기화 (서버/클라이언트 공통)
	virtual void InitializeAbilitySystem();

	// 기본 어빌리티 부여 (서버만)
	virtual void GiveDefaultAbilities();

	// 기본 이펙트 적용 (서버만)
	virtual void ApplyDefaultEffects();

	// 입력 바인딩 (Enhanced Input 사용)
	virtual void BindAbilityInput();

	// =====================================================
	// Ability System Component (Avatar)
	// =====================================================

	// PlayerState에서 가져온 ASC 캐싱
	UPROPERTY()
	UAbilitySystemComponent* AbilitySystemComponent;

	// PlayerState에서 가져온 AttributeSet 캐싱
	UPROPERTY()
	UProximusAttributeSet* AttributeSet;

	// =====================================================
	// Hero 기본 정보
	// =====================================================

	// Hero 이름
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Hero")
	FText HeroName;

	// Hero 역할
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Hero")
	EHeroRole HeroRole;

	// Hero 설명
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Hero")
	FText HeroDescription;

	// =====================================================
	// 기본 어빌리티 설정
	// TODO: DataTable로 변경하여 관리 용이성 향상
	// =====================================================

	// 기본 공격 어빌리티
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TSubclassOf<UGameplayAbility> BasicAttackAbility;

	// 스킬 Q
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TSubclassOf<UGameplayAbility> SkillQ;

	// 스킬 E
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TSubclassOf<UGameplayAbility> SkillE;

	// 스킬 R (궁극기)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TSubclassOf<UGameplayAbility> SkillR;

	// 스킬 RMB (우클릭 스킬)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TSubclassOf<UGameplayAbility> SkillRMB;

	// Passive 어빌리티
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TSubclassOf<UGameplayAbility> PassiveAbility;

	// 모든 기본 어빌리티 배열 (편의용)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Abilities")
	TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;

	// =====================================================
	// 기본 이펙트 설정
	// TODO: 레벨별 스탯 증가 이펙트 적용
	// =====================================================

	// 시작 시 적용할 GameplayEffect (초기 스탯 설정)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Effects")
	TArray<TSubclassOf<UGameplayEffect>> DefaultEffects;

	// =====================================================
	// Enhanced Input 설정
	// TODO: Input Mapping Context를 DataTable로 관리
	// =====================================================

	// Input Mapping Context
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Input")
	UInputMappingContext* HeroMappingContext;

	// 기본 공격 입력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Input")
	UInputAction* InputBasicAttack;

	// 스킬 Q 입력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Input")
	UInputAction* InputSkillQ;

	// 스킬 E 입력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Input")
	UInputAction* InputSkillE;

	// 스킬 R 입력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Input")
	UInputAction* InputSkillR;

	// 스킬 RMB 입력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Proximus|Input")
	UInputAction* InputSkillRMB;

	// =====================================================
	// 스킬 레벨 시스템
	// TODO: UI에서 스킬 레벨업 버튼 구현
	// TODO: 레벨 제한 체크 (Q/E/RMB: 레벨 1~13, R: 레벨 5/9/13)
	// =====================================================

	// 스킬 포인트 (레벨업 시 +1)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Skills")
	int32 SkillPoints;

	// 각 스킬의 현재 레벨
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Skills")
	int32 SkillQLevel;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Skills")
	int32 SkillELevel;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Skills")
	int32 SkillRLevel;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Skills")
	int32 SkillRMBLevel;

	// 스킬 레벨업 함수
	UFUNCTION(BlueprintCallable, Category = "Proximus|Skills", Server, Reliable)
	void Server_LevelUpSkill(FGameplayTag SkillTag);

	// =====================================================
	// 상태 체크
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|State")
	bool IsDead() const;

	UFUNCTION(BlueprintCallable, Category = "Proximus|State")
	bool IsAlive() const { return !IsDead(); }

	// =====================================================
	// 죽음/리스폰 처리
	// TODO: 죽음 애니메이션 재생
	// TODO: 리스폰 타이머 시작
	// TODO: 골드 페널티
	// =====================================================

	UFUNCTION(BlueprintCallable, Category = "Proximus|Death")
	virtual void Die(AController* Killer);

	UFUNCTION(BlueprintCallable, Category = "Proximus|Death")
	virtual void Respawn();

	// =====================================================
	// 어빌리티 입력 핸들러
	// TODO: Gameplay Tag 기반 입력 시스템으로 변경
	// =====================================================

	void OnBasicAttackPressed();
	void OnSkillQPressed();
	void OnSkillEPressed();
	void OnSkillRPressed();
	void OnSkillRMBPressed();

	// =====================================================
	// 델리게이트 (UI 업데이트용)
	// TODO: 블루프린트에서 바인딩 가능하도록 구현
	// =====================================================

	// DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChanged, float, NewHealth);
	// UPROPERTY(BlueprintAssignable, Category = "Proximus|Events")
	// FOnHealthChanged OnHealthChanged;

private:
	// ASC 초기화 완료 여부
	bool bAbilitySystemInitialized;

	// 죽음 상태 여부
	bool bIsDead;
};
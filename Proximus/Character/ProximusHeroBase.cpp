// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusHeroBase.h"
#include "../Player/ProximusPlayerState.h"
#include "../AbilitySystem/ProximusAttributeSet.h"
#include "AbilitySystemComponent.h"
// #include "GameplayAbility.h"
#include "GameplayEffect.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Proximus/Components/ProximusGoldComponent.h"

AProximusHeroBase::AProximusHeroBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// 충돌 설정
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// 회전 설정 (캐릭터는 이동 방향으로 회전)
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// 네트워크 복제 설정
	bReplicates = true;
	NetUpdateFrequency = 66.0f;
	MinNetUpdateFrequency = 33.0f;

	// 초기값
	AbilitySystemComponent = nullptr;
	AttributeSet = nullptr;
	bAbilitySystemInitialized = false;
	bIsDead = false;

	// 스킬 레벨 초기화
	SkillPoints = 0;
	SkillQLevel = 0;
	SkillELevel = 0;
	SkillRLevel = 0;
	SkillRMBLevel = 0;

	// Hero 기본 정보 설정
	HeroName = FText::FromString(TEXT("Hero"));
	HeroRole = EHeroRole::Fighter;
	HeroDescription = FText::FromString(TEXT("Hero Description"));
}

void AProximusHeroBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 스킬 레벨 복제
	DOREPLIFETIME(AProximusHeroBase, SkillPoints);
	DOREPLIFETIME(AProximusHeroBase, SkillQLevel);
	DOREPLIFETIME(AProximusHeroBase, SkillELevel);
	DOREPLIFETIME(AProximusHeroBase, SkillRLevel);
	DOREPLIFETIME(AProximusHeroBase, SkillRMBLevel);
}

void AProximusHeroBase::BeginPlay()
{
	Super::BeginPlay();

	// TODO: 팀 컬러 머티리얼 파라미터 설정
	// TODO: 미니맵 아이콘 생성
}

void AProximusHeroBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// TODO: 이동 속도 어트리뷰트를 CharacterMovement에 동기화
	if (AttributeSet && GetCharacterMovement())
	{
		float MovementSpeed = AttributeSet->GetMovementSpeed();
		GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;
	}
}

void AProximusHeroBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Enhanced Input 바인딩
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// TODO: Input Mapping Context 추가는 PlayerController에서 처리하는 것이 더 적절할 수 있음
		
		BindAbilityInput();
	}
}

void AProximusHeroBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// 서버에서 실행됨
	if (AProximusPlayerState* PS = GetPlayerState<AProximusPlayerState>())
	{
		// PlayerState에서 ASC 가져오기
		AbilitySystemComponent = PS->GetAbilitySystemComponent();
		AttributeSet = PS->GetAttributeSet();

		// ASC에 Avatar 설정 (Owner는 PlayerState, Avatar는 자신)
		AbilitySystemComponent->InitAbilityActorInfo(PS, this);

		// Ability System 초기화
		InitializeAbilitySystem();

		// 기본 어빌리티 부여
		GiveDefaultAbilities();

		// 기본 이펙트 적용
		ApplyDefaultEffects();
	}
}

void AProximusHeroBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// 클라이언트에서 실행됨
	if (AProximusPlayerState* PS = GetPlayerState<AProximusPlayerState>())
	{
		// PlayerState에서 ASC 가져오기
		AbilitySystemComponent = PS->GetAbilitySystemComponent();
		AttributeSet = PS->GetAttributeSet();

		// ASC에 Avatar 설정
		AbilitySystemComponent->InitAbilityActorInfo(PS, this);

		// Ability System 초기화 (클라이언트)
		InitializeAbilitySystem();
	}
}

UAbilitySystemComponent* AProximusHeroBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

// =====================================================
// Ability System 초기화
// =====================================================

void AProximusHeroBase::InitializeAbilitySystem()
{
	if (!AbilitySystemComponent || bAbilitySystemInitialized)
	{
		return;
	}

	bAbilitySystemInitialized = true;

	// TODO: AttributeSet 변경 델리게이트 바인딩
	// AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UProximusAttributeSet::GetHealthAttribute())
	//     .AddUObject(this, &AProximusHeroBase::OnHealthChanged);

	// TODO: Gameplay Tag 변경 델리게이트 바인딩 (상태 이상 등)
	// AbilitySystemComponent->RegisterGameplayTagEvent(FGameplayTag::RequestGameplayTag(FName("State.Stunned")))
	//     .AddUObject(this, &AProximusHeroBase::OnStunTagChanged);

	// TODO: 죽음 Gameplay Event 리스너 등록
}

void AProximusHeroBase::GiveDefaultAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	// 기본 공격 어빌리티 부여
	if (BasicAttackAbility)
	{
		FGameplayAbilitySpec Spec(BasicAttackAbility, 1, INDEX_NONE, this);
		AbilitySystemComponent->GiveAbility(Spec);
	}

	// 스킬 Q 부여
	if (SkillQ)
	{
		FGameplayAbilitySpec Spec(SkillQ, 1, INDEX_NONE, this);
		AbilitySystemComponent->GiveAbility(Spec);
	}

	// 스킬 E 부여
	if (SkillE)
	{
		FGameplayAbilitySpec Spec(SkillE, 1, INDEX_NONE, this);
		AbilitySystemComponent->GiveAbility(Spec);
	}

	// 스킬 R 부여
	if (SkillR)
	{
		FGameplayAbilitySpec Spec(SkillR, 1, INDEX_NONE, this);
		AbilitySystemComponent->GiveAbility(Spec);
	}

	// 스킬 RMB 부여
	if (SkillRMB)
	{
		FGameplayAbilitySpec Spec(SkillRMB, 1, INDEX_NONE, this);
		AbilitySystemComponent->GiveAbility(Spec);
	}

	// Passive 어빌리티 부여 및 자동 활성화
	if (PassiveAbility)
	{
		FGameplayAbilitySpec Spec(PassiveAbility, 1, INDEX_NONE, this);
		FGameplayAbilitySpecHandle Handle = AbilitySystemComponent->GiveAbility(Spec);
		
		// Passive는 즉시 활성화
		AbilitySystemComponent->TryActivateAbility(Handle);
	}

	// TODO: DefaultAbilities 배열로 통합 관리
}

void AProximusHeroBase::ApplyDefaultEffects()
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	// 기본 이펙트 적용 (초기 스탯 설정 등)
	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	for (TSubclassOf<UGameplayEffect>& EffectClass : DefaultEffects)
	{
		if (EffectClass)
		{
			FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
				EffectClass, 
				1, // Level
				EffectContext
			);

			if (SpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
	}

	// TODO: 레벨별 스탯 증가 이펙트 적용
}

void AProximusHeroBase::BindAbilityInput()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// TODO: Enhanced Input과 GAS를 연동하는 더 나은 방법 구현
	// TODO: Gameplay Tag 기반 입력 바인딩 시스템 구현
	
	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);

	if (InputBasicAttack)
	{
		EnhancedInputComponent->BindAction(InputBasicAttack, ETriggerEvent::Triggered, this, &AProximusHeroBase::OnBasicAttackPressed);
	}

	if (InputSkillQ)
	{
		EnhancedInputComponent->BindAction(InputSkillQ, ETriggerEvent::Triggered, this, &AProximusHeroBase::OnSkillQPressed);
	}

	if (InputSkillE)
	{
		EnhancedInputComponent->BindAction(InputSkillE, ETriggerEvent::Triggered, this, &AProximusHeroBase::OnSkillEPressed);
	}

	if (InputSkillR)
	{
		EnhancedInputComponent->BindAction(InputSkillR, ETriggerEvent::Triggered, this, &AProximusHeroBase::OnSkillRPressed);
	}

	if (InputSkillRMB)
	{
		EnhancedInputComponent->BindAction(InputSkillRMB, ETriggerEvent::Triggered, this, &AProximusHeroBase::OnSkillRMBPressed);
	}
}

// =====================================================
// 스킬 레벨업
// =====================================================

void AProximusHeroBase::Server_LevelUpSkill_Implementation(FGameplayTag SkillTag)
{
	if (!HasAuthority() || SkillPoints <= 0)
	{
		return;
	}

	// TODO: Gameplay Tag 기반 스킬 레벨업 시스템 구현
	// TODO: 레벨 제한 체크
	// - Q/E/RMB: 최대 레벨 4, Hero 레벨 1부터 가능
	// - R: 최대 레벨 3, Hero 레벨 5/9/13에만 가능

	// 임시 구현 예시
	// if (SkillTag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Ability.Skill.Q"))))
	// {
	//     if (SkillQLevel < 4)
	//     {
	//         SkillQLevel++;
	//         SkillPoints--;
	//         // TODO: 어빌리티 레벨 업데이트
	//     }
	// }
}

// =====================================================
// 상태 체크
// =====================================================

bool AProximusHeroBase::IsDead() const
{
	if (AttributeSet)
	{
		return AttributeSet->GetHealth() <= 0.0f;
	}
	return bIsDead;
}

// =====================================================
// 죽음/리스폰
// =====================================================

void AProximusHeroBase::Die(AController* Killer)
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	bIsDead = true;

	// PlayerState에 Deaths 증가
	if (AProximusPlayerState* PS = GetPlayerState<AProximusPlayerState>())
	{
		PS->AddDeath();
		
		// 킬 스트릭 리셋
		if (UProximusGoldComponent* GoldComp = PS->FindComponentByClass<UProximusGoldComponent>())
		{
			GoldComp->ResetKillingSpree();
		}
	}

	// Killer의 킬 보상 처리
	if (Killer)
	{
		if (AProximusPlayerState* KillerPS = Killer->GetPlayerState<AProximusPlayerState>())
		{
			if (UProximusGoldComponent* GoldComp = KillerPS->FindComponentByClass<UProximusGoldComponent>())
			{
				// 죽은 Hero의 레벨 정보로 보상 계산
				if (AProximusPlayerState* VictimPS = GetPlayerState<AProximusPlayerState>())
				{
					if (UProximusAttributeSet* VictimAttr = VictimPS->GetAttributeSet())
					{
						int32 VictimLevel = static_cast<int32>(VictimAttr->GetLevel());
						GoldComp->ProcessHeroKillBounty(VictimLevel, GetActorLocation());
					}
				}
			}
		}
	}

	// TODO: 어시스트 계산 및 처리 (10초 이내 데미지를 준 플레이어들)
	// TODO: 죽음 애니메이션 재생
	// TODO: 입력 비활성화
	// TODO: 충돌 비활성화
	// TODO: 골드 페널티
	// TODO: 리스폰 타이머 시작

	// 모든 어빌리티 취소
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
	}

	// 캐릭터 움직임 정지
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}

	// 몇 초 후 Actor 파괴 (리스폰은 GameMode에서 처리)
	SetLifeSpan(5.0f);
}

void AProximusHeroBase::Respawn()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsDead = false;

	// TODO: 체력/마나 회복
	if (AttributeSet)
	{
		AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
		AttributeSet->SetMana(AttributeSet->GetMaxMana());
	}

	// TODO: 움직임 활성화
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}

	// TODO: 리스폰 이펙트 재생
}

// =====================================================
// 어빌리티 입력 핸들러
// TODO: Gameplay Ability Spec Handle을 저장하여 직접 활성화
// =====================================================

void AProximusHeroBase::OnBasicAttackPressed()
{
	if (AbilitySystemComponent && BasicAttackAbility)
	{
		// TODO: Gameplay Tag로 어빌리티 찾아서 활성화
		// AbilitySystemComponent->TryActivateAbilitiesByTag(
		//     FGameplayTagContainer(FGameplayTag::RequestGameplayTag(FName("Ability.BasicAttack")))
		// );
	}
}

void AProximusHeroBase::OnSkillQPressed()
{
	if (AbilitySystemComponent && SkillQ)
	{
		// TODO: 스킬 레벨이 0이면 활성화 불가
		if (SkillQLevel <= 0)
		{
			return;
		}

		// TODO: Gameplay Tag로 어빌리티 활성화
	}
}

void AProximusHeroBase::OnSkillEPressed()
{
	if (AbilitySystemComponent && SkillE)
	{
		if (SkillELevel <= 0)
		{
			return;
		}

		// TODO: Gameplay Tag로 어빌리티 활성화
	}
}

void AProximusHeroBase::OnSkillRPressed()
{
	if (AbilitySystemComponent && SkillR)
	{
		if (SkillRLevel <= 0)
		{
			return;
		}

		// TODO: Gameplay Tag로 어빌리티 활성화
	}
}

void AProximusHeroBase::OnSkillRMBPressed()
{
	if (AbilitySystemComponent && SkillRMB)
	{
		if (SkillRMBLevel <= 0)
		{
			return;
		}

		// TODO: Gameplay Tag로 어빌리티 활성화
	}
}
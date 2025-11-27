// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusPlayerState.h"
#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Components/ProximusCardComponent.h"
#include "Proximus/Components/ProximusExperienceComponent.h"
#include "Proximus/Components/ProximusGoldComponent.h"
#include "Proximus/Components/ProximusGemComponent.h"
#include "Proximus/Systems/ProximusAttributeSystem.h"
#include "AbilitySystemComponent.h"
#include "Net/UnrealNetwork.h"

AProximusPlayerState::AProximusPlayerState()
{
	// AbilitySystemComponent 생성 (Owner Actor)
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	
	// Mixed Replication Mode 설정 (MOBA에 최적화)
	// - Gameplay Effects: Owner에게만 복제
	// - Gameplay Cues: 모든 클라이언트에 복제
	// - Gameplay Tags: 모든 클라이언트에 복제
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// AttributeSet 생성
	AttributeSet = CreateDefaultSubobject<UProximusAttributeSet>(TEXT("AttributeSet"));

	// 경험치/골드/속성/카드/Gem 컴포넌트 생성
	ExperienceComponent = CreateDefaultSubobject<UProximusExperienceComponent>(TEXT("ExperienceComponent"));
	GoldComponent = CreateDefaultSubobject<UProximusGoldComponent>(TEXT("GoldComponent"));
	AttributeSystem = CreateDefaultSubobject<UProximusAttributeSystem>(TEXT("AttributeSystem"));
	CardComponent = CreateDefaultSubobject<UProximusCardComponent>(TEXT("CardComponent"));
	GemComponent = CreateDefaultSubobject<UProximusGemComponent>(TEXT("GemComponent"));

	// PlayerState는 항상 복제되도록 설정 (MOBA에서 중요)
	NetUpdateFrequency = 100.0f;
	MinNetUpdateFrequency = 33.0f;

	// 기본값 초기화
	TeamId = 0;
	Kills = 0;
	Deaths = 0;
	Assists = 0;
	CreepScore = 0;
	TowerDestroys = 0;
	Amber = 0.0f;
}

void AProximusPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// AbilitySystemComponent 복제
	DOREPLIFETIME(AProximusPlayerState, AbilitySystemComponent);
	DOREPLIFETIME(AProximusPlayerState, AttributeSet);

	// 팀 정보 복제
	DOREPLIFETIME(AProximusPlayerState, TeamId);

	// Hero 정보 복제
	DOREPLIFETIME(AProximusPlayerState, SelectedHeroClass);

	// 통계 복제
	DOREPLIFETIME(AProximusPlayerState, Kills);
	DOREPLIFETIME(AProximusPlayerState, Deaths);
	DOREPLIFETIME(AProximusPlayerState, Assists);
	DOREPLIFETIME(AProximusPlayerState, CreepScore);
	DOREPLIFETIME(AProximusPlayerState, TowerDestroys);

	// 경제 복제
	DOREPLIFETIME(AProximusPlayerState, Amber);
}

void AProximusPlayerState::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		// Owner를 자기 자신(PlayerState)으로 설정
		// Avatar는 나중에 Hero Character가 생성될 때 설정됨
		AbilitySystemComponent->InitAbilityActorInfo(this, nullptr);

		// TODO: 기본 Passive 어빌리티 부여 (팀 버프 등)
		// TODO: 레벨업 이벤트 바인딩
	}
}

UAbilitySystemComponent* AProximusPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

// =====================================================
// 팀 관리
// =====================================================

void AProximusPlayerState::SetTeamId(int32 NewTeamId)
{
	if (HasAuthority())
	{
		TeamId = NewTeamId;
		// TODO: 팀 변경 이벤트 브로드캐스트
	}
}

// =====================================================
// Hero 정보
// =====================================================

void AProximusPlayerState::SetSelectedHeroClass(TSubclassOf<AProximusHeroBase> HeroClass)
{
	if (HasAuthority())
	{
		SelectedHeroClass = HeroClass;
		// TODO: Hero 선택 이벤트 브로드캐스트
	}
}

// =====================================================
// 전투 통계
// =====================================================

void AProximusPlayerState::AddKill()
{
	if (HasAuthority())
	{
		Kills++;
		// TODO: 킬 보상 지급 (Amber, 경험치)
		// TODO: 킬 알림 UI 표시
	}
}

void AProximusPlayerState::AddDeath()
{
	if (HasAuthority())
	{
		Deaths++;
		// TODO: 데스 페널티 (골드 손실, 리스폰 대기 시간)
		// TODO: 연속 킬 스트릭 초기화
	}
}

void AProximusPlayerState::AddAssist()
{
	if (HasAuthority())
	{
		Assists++;
		// TODO: 어시스트 보상 지급
	}
}

// =====================================================
// 경제 시스템
// =====================================================

void AProximusPlayerState::AddAmber(float Amount)
{
	if (HasAuthority() && Amount > 0.0f)
	{
		Amber += Amount;
		// TODO: Amber 획득 UI 표시
		// TODO: 카드 구매 가능 여부 체크
	}
}

bool AProximusPlayerState::SpendAmber(float Amount)
{
	if (HasAuthority() && Amount > 0.0f)
	{
		if (Amber >= Amount)
		{
			Amber -= Amount;
			// TODO: Amber 소비 로그
			return true;
		}
	}
	return false;
}

// =====================================================
// 복제 콜백 함수들
// =====================================================

void AProximusPlayerState::OnRep_Kills()
{
	// TODO: 스코어보드 UI 업데이트
	// TODO: 킬 사운드/이펙트 재생
}

void AProximusPlayerState::OnRep_Deaths()
{
	// TODO: 스코어보드 UI 업데이트
}

void AProximusPlayerState::OnRep_Assists()
{
	// TODO: 스코어보드 UI 업데이트
}

void AProximusPlayerState::OnRep_Amber()
{
	// TODO: Amber UI 업데이트
	// TODO: 카드 샵 UI 업데이트 (구매 가능 카드 하이라이트)
}
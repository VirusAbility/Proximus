// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusExperienceComponent.h"
#include "../Player/ProximusPlayerState.h"
#include "../AbilitySystem/ProximusAttributeSet.h"
#include "../Character/ProximusHeroBase.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

UProximusExperienceComponent::UProximusExperienceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	MaxLevel = 20;
	CachedLevel = 1;
	OwnerPlayerState = nullptr;
	AttributeSet = nullptr;
}

void UProximusExperienceComponent::BeginPlay()
{
	Super::BeginPlay();

	// PlayerState 및 AttributeSet 참조 캐싱
	OwnerPlayerState = Cast<AProximusPlayerState>(GetOwner());
	if (OwnerPlayerState)
	{
		AttributeSet = OwnerPlayerState->GetAttributeSet();
		CachedLevel = GetCurrentLevel();
	}
}

void UProximusExperienceComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// 이 컴포넌트 자체는 복제 데이터가 없음 (AttributeSet에 저장됨)
}

// =====================================================
// 경험치 시스템
// =====================================================

void UProximusExperienceComponent::AddExperience(float Amount)
{
	if (!GetOwner()->HasAuthority() || !AttributeSet || Amount <= 0.0f)
	{
		return;
	}

	// 최대 레벨이면 경험치 획득 안됨
	if (IsMaxLevel())
	{
		return;
	}

	// 경험치 추가
	float NewExperience = AttributeSet->GetExperience() + Amount;
	AttributeSet->SetExperience(NewExperience);

	// TODO: 경험치 획득 이벤트 브로드캐스트
	// OnExperienceGained.Broadcast(Amount);

	// 레벨업 체크
	CheckAndProcessLevelUp();
}

int32 UProximusExperienceComponent::GetCurrentLevel() const
{
	if (AttributeSet)
	{
		return static_cast<int32>(AttributeSet->GetLevel());
	}
	return 1;
}

float UProximusExperienceComponent::GetCurrentExperience() const
{
	if (AttributeSet)
	{
		return AttributeSet->GetExperience();
	}
	return 0.0f;
}

float UProximusExperienceComponent::GetRequiredExperienceForNextLevel() const
{
	if (IsMaxLevel())
	{
		return 0.0f;
	}

	int32 NextLevel = GetCurrentLevel() + 1;
	FProximusHeroLevelData* NextLevelData = GetLevelData(NextLevel);
	
	if (NextLevelData)
	{
		return NextLevelData->CumulativeXP;
	}

	return 0.0f;
}

float UProximusExperienceComponent::GetLevelProgress() const
{
	if (IsMaxLevel())
	{
		return 1.0f;
	}

	int32 CurrentLevel = GetCurrentLevel();
	float CurrentXP = GetCurrentExperience();

	// 현재 레벨의 시작 경험치
	FProximusHeroLevelData* CurrentLevelData = GetLevelData(CurrentLevel);
	float CurrentLevelXP = CurrentLevelData ? CurrentLevelData->CumulativeXP : 0.0f;

	// 다음 레벨의 필요 경험치
	float NextLevelXP = GetRequiredExperienceForNextLevel();

	if (NextLevelXP <= CurrentLevelXP)
	{
		return 1.0f;
	}

	// 진행도 계산 (현재 레벨 구간 내에서의 비율)
	float Progress = (CurrentXP - CurrentLevelXP) / (NextLevelXP - CurrentLevelXP);
	return FMath::Clamp(Progress, 0.0f, 1.0f);
}

void UProximusExperienceComponent::CheckAndProcessLevelUp()
{
	if (!GetOwner()->HasAuthority() || !AttributeSet || !HeroLevelCurveTable)
	{
		return;
	}

	int32 CurrentLevel = GetCurrentLevel();
	float CurrentXP = GetCurrentExperience();

	// 레벨업 가능한지 반복 체크 (여러 레벨 한번에 올릴 수도 있음)
	while (CurrentLevel < MaxLevel)
	{
		int32 NextLevel = CurrentLevel + 1;
		FProximusHeroLevelData* NextLevelData = GetLevelData(NextLevel);

		if (!NextLevelData)
		{
			break;
		}

		// 다음 레벨 경험치에 도달했는가?
		if (CurrentXP >= NextLevelData->CumulativeXP)
		{
			// 레벨업!
			LevelUp(*NextLevelData);
			CurrentLevel = NextLevel;
		}
		else
		{
			break;
		}
	}
}

void UProximusExperienceComponent::LevelUp(const FProximusHeroLevelData& LevelData)
{
	if (!AttributeSet)
	{
		return;
	}

	// 레벨 증가
	AttributeSet->SetLevel(static_cast<float>(LevelData.Level));

	// 스탯 증가 적용
	AttributeSet->SetMaxHealth(AttributeSet->GetMaxHealth() + LevelData.HealthBonus);
	AttributeSet->SetMaxMana(AttributeSet->GetMaxMana() + LevelData.ManaBonus);
	AttributeSet->SetPhysicalDamage(AttributeSet->GetPhysicalDamage() + LevelData.PhysicalDamageBonus);
	AttributeSet->SetEnergyDamage(AttributeSet->GetEnergyDamage() + LevelData.EnergyDamageBonus);
	AttributeSet->SetAttackSpeed(AttributeSet->GetAttackSpeed() + LevelData.AttackSpeedBonus);

	// 체력/마나를 최대치로 회복 (레벨업 보상)
	AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
	AttributeSet->SetMana(AttributeSet->GetMaxMana());

	// 스킬 포인트 부여
	if (OwnerPlayerState)
	{
		if (APawn* Pawn = OwnerPlayerState->GetPawn())
		{
			if (AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Pawn))
			{
				Hero->SkillPoints += LevelData.SkillPoints;
			}
		}
	}

	// TODO: 레벨업 이벤트 브로드캐스트
	// OnLevelUp.Broadcast(LevelData.Level, LevelData.SkillPoints);

	// TODO: 레벨업 이펙트/사운드 재생
	// TODO: 화면에 "LEVEL UP!" 알림 표시
}

FProximusHeroLevelData* UProximusExperienceComponent::GetLevelData(int32 Level) const
{
	if (!HeroLevelCurveTable)
	{
		return nullptr;
	}

	FName RowName = FName(*FString::Printf(TEXT("Level%d"), Level));
	return HeroLevelCurveTable->FindRow<FProximusHeroLevelData>(RowName, TEXT(""));
}

// =====================================================
// 경험치 공유 시스템
// =====================================================

void UProximusExperienceComponent::DistributeExperienceToNearbyAllies(UWorld* World, FVector SourceLocation, float Amount, int32 TeamId, float ShareRadius)
{
	if (!World || Amount <= 0.0f)
	{
		return;
	}

	// 근처의 모든 Hero 찾기
	TArray<AActor*> AllHeroes;
	UGameplayStatics::GetAllActorsOfClass(World, AProximusHeroBase::StaticClass(), AllHeroes);

	// 공유 범위 내의 같은 팀 플레이어 찾기
	TArray<AProximusPlayerState*> EligiblePlayers;

	for (AActor* Actor : AllHeroes)
	{
		AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor);
		if (!Hero)
		{
			continue;
		}

		// 거리 체크
		float Distance = FVector::Dist(SourceLocation, Hero->GetActorLocation());
		if (Distance > ShareRadius)
		{
			continue;
		}

		// 같은 팀인지 체크
		AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>();
		if (PS && PS->GetTeamId() == TeamId)
		{
			EligiblePlayers.Add(PS);
		}
	}

	// 경험치 균등 분배
	if (EligiblePlayers.Num() > 0)
	{
		float SharedXP = Amount / EligiblePlayers.Num();

		for (AProximusPlayerState* PS : EligiblePlayers)
		{
			// PlayerState의 ExperienceComponent에 경험치 추가
			if (UProximusExperienceComponent* ExpComp = PS->FindComponentByClass<UProximusExperienceComponent>())
			{
				ExpComp->AddExperience(SharedXP);
			}
		}
	}
}
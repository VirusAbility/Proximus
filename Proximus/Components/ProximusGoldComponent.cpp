// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusGoldComponent.h"
#include "../Player/ProximusPlayerState.h"
#include "../Character/ProximusHeroBase.h"
#include "ProximusExperienceComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameStateBase.h"

UProximusGoldComponent::UProximusGoldComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	OwnerPlayerState = nullptr;
	KillingSpreeCount = 0;
}

void UProximusGoldComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerPlayerState = Cast<AProximusPlayerState>(GetOwner());
}

void UProximusGoldComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UProximusGoldComponent, KillingSpreeCount);
}

// =====================================================
// 골드 시스템
// =====================================================

void UProximusGoldComponent::AddGold(float Amount)
{
	if (!GetOwner()->HasAuthority() || !OwnerPlayerState || Amount <= 0.0f)
	{
		return;
	}

	OwnerPlayerState->AddAmber(Amount);

	// TODO: 골드 획득 이벤트 브로드캐스트
	// OnGoldGained.Broadcast(Amount);
}

bool UProximusGoldComponent::SpendGold(float Amount)
{
	if (!GetOwner()->HasAuthority() || !OwnerPlayerState || Amount <= 0.0f)
	{
		return false;
	}

	bool bSuccess = OwnerPlayerState->SpendAmber(Amount);

	if (bSuccess)
	{
		// TODO: 골드 소비 이벤트 브로드캐스트
		// OnGoldSpent.Broadcast(Amount);
	}

	return bSuccess;
}

float UProximusGoldComponent::GetCurrentGold() const
{
	if (OwnerPlayerState)
	{
		return OwnerPlayerState->GetAmber();
	}
	return 0.0f;
}

// =====================================================
// 보상 시스템
// =====================================================

void UProximusGoldComponent::ProcessMinionKillBounty(FName MinionType, FVector MinionLocation)
{
	if (!GetOwner()->HasAuthority() || !MinionBountyTable || !OwnerPlayerState)
	{
		return;
	}

	// 보상 데이터 가져오기
	FProximusMinionBountyData* BountyData = MinionBountyTable->FindRow<FProximusMinionBountyData>(MinionType, TEXT(""));
	if (!BountyData)
	{
		return;
	}

	// 라스트힛 플레이어에게 100% 골드
	AddGold(BountyData->GoldBounty);

	// 근처 아군에게 골드 공유 (60%)
	DistributeGoldToNearbyAllies(
		GetWorld(), 
		OwnerPlayerState, 
		BountyData->GoldBounty, 
		MinionLocation, 
		BountyData->SharedGoldPercent, 
		BountyData->SharedXPRadius
	);

	// 경험치는 근처 모든 아군에게 균등 분배 (라스트힛 플레이어 포함)
	UProximusExperienceComponent::DistributeExperienceToNearbyAllies(
		GetWorld(), 
		MinionLocation, 
		BountyData->XPBounty, 
		OwnerPlayerState->GetTeamId(), 
		BountyData->SharedXPRadius
	);
}

void UProximusGoldComponent::ProcessStructureDestroyBounty(FName StructureType, FVector StructureLocation)
{
	if (!GetOwner()->HasAuthority() || !StructureBountyTable || !OwnerPlayerState)
	{
		return;
	}

	// 보상 데이터 가져오기
	FProximusStructureBountyData* BountyData = StructureBountyTable->FindRow<FProximusStructureBountyData>(StructureType, TEXT(""));
	if (!BountyData)
	{
		return;
	}

	// 팀 전체에 골드 지급
	DistributeGoldToTeam(GetWorld(), OwnerPlayerState->GetTeamId(), BountyData->TeamGoldBounty);

	// 라스트힛 플레이어에게 추가 골드
	AddGold(BountyData->LastHitGoldBonus);

	// 경험치는 근처 아군에게만 지급
	UProximusExperienceComponent::DistributeExperienceToNearbyAllies(
		GetWorld(), 
		StructureLocation, 
		BountyData->XPBounty, 
		OwnerPlayerState->GetTeamId(), 
		BountyData->SharedXPRadius
	);

	// TODO: 구조물 파괴 알림 (팀 전체)
	// TODO: 타워 파괴 사운드/이펙트
}

void UProximusGoldComponent::ProcessHeroKillBounty(int32 VictimLevel, FVector KillLocation)
{
	if (!GetOwner()->HasAuthority() || !HeroKillBountyTable || !OwnerPlayerState)
	{
		return;
	}

	// 보상 데이터 가져오기
	FName RowName = FName(*FString::Printf(TEXT("Level%d"), VictimLevel));
	FProximusHeroKillBountyData* BountyData = HeroKillBountyTable->FindRow<FProximusHeroKillBountyData>(RowName, TEXT(""));
	if (!BountyData)
	{
		return;
	}

	// 킬 스트릭 배율 적용
	float KillSpreeMultiplier = GetKillingSpreeMultiplier();
	float FinalGold = BountyData->BaseKillGold * KillSpreeMultiplier;

	// 킬 골드 지급
	AddGold(FinalGold);

	// 경험치 지급
	if (UProximusExperienceComponent* ExpComp = OwnerPlayerState->FindComponentByClass<UProximusExperienceComponent>())
	{
		ExpComp->AddExperience(BountyData->XPBounty);
	}

	// 킬 스트릭 증가
	IncrementKillingSpree();

	// PlayerState에 킬 기록
	OwnerPlayerState->AddKill();

	// TODO: 킬 알림 (팀 전체)
	// TODO: 킬 스트릭 알림 (더블킬, 트리플킬 등)
}

void UProximusGoldComponent::ProcessAssistBounty(int32 VictimLevel)
{
	if (!GetOwner()->HasAuthority() || !HeroKillBountyTable || !OwnerPlayerState)
	{
		return;
	}

	// 보상 데이터 가져오기
	FName RowName = FName(*FString::Printf(TEXT("Level%d"), VictimLevel));
	FProximusHeroKillBountyData* BountyData = HeroKillBountyTable->FindRow<FProximusHeroKillBountyData>(RowName, TEXT(""));
	if (!BountyData)
	{
		return;
	}

	// 어시스트 골드 (킬 골드의 50%)
	float AssistGold = BountyData->BaseKillGold * BountyData->AssistGoldPercent;
	AddGold(AssistGold);

	// 어시스트 경험치 (킬 경험치의 50%)
	float AssistXP = BountyData->XPBounty * BountyData->AssistXPPercent;
	if (UProximusExperienceComponent* ExpComp = OwnerPlayerState->FindComponentByClass<UProximusExperienceComponent>())
	{
		ExpComp->AddExperience(AssistXP);
	}

	// PlayerState에 어시스트 기록
	OwnerPlayerState->AddAssist();

	// TODO: 어시스트 알림
}

// =====================================================
// 골드 공유 시스템
// =====================================================

void UProximusGoldComponent::DistributeGoldToNearbyAllies(UWorld* World, AProximusPlayerState* LastHitterPS, float Amount, FVector SourceLocation, float SharedPercent, float ShareRadius)
{
	if (!World || !LastHitterPS || Amount <= 0.0f || SharedPercent <= 0.0f)
	{
		return;
	}

	// 근처의 모든 Hero 찾기
	TArray<AActor*> AllHeroes;
	UGameplayStatics::GetAllActorsOfClass(World, AProximusHeroBase::StaticClass(), AllHeroes);

	// 공유 범위 내의 같은 팀 플레이어 찾기 (라스트힛 플레이어 제외)
	TArray<AProximusPlayerState*> EligiblePlayers;

	for (AActor* Actor : AllHeroes)
	{
		AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor);
		if (!Hero)
		{
			continue;
		}

		AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>();
		if (!PS || PS == LastHitterPS)
		{
			continue; // 라스트힛 플레이어는 제외
		}

		// 거리 체크
		float Distance = FVector::Dist(SourceLocation, Hero->GetActorLocation());
		if (Distance > ShareRadius)
		{
			continue;
		}

		// 같은 팀인지 체크
		if (PS->GetTeamId() == LastHitterPS->GetTeamId())
		{
			EligiblePlayers.Add(PS);
		}
	}

	// 골드 균등 분배
	if (EligiblePlayers.Num() > 0)
	{
		float SharedGold = (Amount * SharedPercent) / EligiblePlayers.Num();

		for (AProximusPlayerState* PS : EligiblePlayers)
		{
			if (UProximusGoldComponent* GoldComp = PS->FindComponentByClass<UProximusGoldComponent>())
			{
				GoldComp->AddGold(SharedGold);
			}
		}
	}
}

void UProximusGoldComponent::DistributeGoldToTeam(UWorld* World, int32 TeamId, float Amount)
{
	if (!World || Amount <= 0.0f)
	{
		return;
	}

	AGameStateBase* GameState = World->GetGameState();
	if (!GameState)
	{
		return;
	}

	// 해당 팀의 모든 플레이어에게 골드 지급
	for (APlayerState* PS : GameState->PlayerArray)
	{
		AProximusPlayerState* ProxPS = Cast<AProximusPlayerState>(PS);
		if (ProxPS && ProxPS->GetTeamId() == TeamId)
		{
			if (UProximusGoldComponent* GoldComp = ProxPS->FindComponentByClass<UProximusGoldComponent>())
			{
				GoldComp->AddGold(Amount);
			}
		}
	}
}

// =====================================================
// 킬 스트릭 시스템
// =====================================================

void UProximusGoldComponent::IncrementKillingSpree()
{
	if (GetOwner()->HasAuthority())
	{
		KillingSpreeCount++;

		// TODO: 킬 스트릭 알림
		// 2킬: Double Kill
		// 3킬: Triple Kill
		// 4킬: Quadra Kill
		// 5킬 이상: Rampage!
	}
}

void UProximusGoldComponent::ResetKillingSpree()
{
	if (GetOwner()->HasAuthority())
	{
		KillingSpreeCount = 0;
	}
}

float UProximusGoldComponent::GetKillingSpreeMultiplier() const
{
	// 킬 스트릭에 따른 보너스 배율
	// 예: 3킬 = 1.2배, 5킬 = 1.5배
	if (KillingSpreeCount >= 5)
	{
		return 1.5f;
	}
	else if (KillingSpreeCount >= 3)
	{
		return 1.2f;
	}
	
	return 1.0f;
}
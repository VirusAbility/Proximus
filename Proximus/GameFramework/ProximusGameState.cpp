// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusGameState.h"
#include "../Player/ProximusPlayerState.h"
#include "../Components/ProximusGoldComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Engine/World.h"

AProximusGameState::AProximusGameState()
{
	PrimaryActorTick.bCanEverTick = true;

	CurrentGoldPerSecond = 1.0f;
	GameStartTime = 0.0f;
	Team1Score = 0;
	Team2Score = 0;
	Team1TowerDestroyed = 0;
	Team2TowerDestroyed = 0;
	bGameEnded = false;
	WinningTeam = 0;
	TotalMinionsKilled = 0;
	TotalHeroKills = 0;

	// 억제기 상태 초기화 (3개 레인)
	Team1InhibitorsDestroyed.SetNum(3);
	Team2InhibitorsDestroyed.SetNum(3);
	for (int32 i = 0; i < 3; i++)
	{
		Team1InhibitorsDestroyed[i] = false;
		Team2InhibitorsDestroyed[i] = false;
	}
}

void AProximusGameState::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		// 게임 시작 시간 기록
		GameStartTime = GetServerWorldTimeSeconds();

		// Passive Gold 지급 시작
		StartGoldDrip();
	}
}

void AProximusGameState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 서버에서만 실행
	if (HasAuthority())
	{
		// 게임 시간에 따라 골드 지급률 업데이트 (매 프레임 체크)
		UpdateGoldDripRate();
	}
}

void AProximusGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusGameState, CurrentGoldPerSecond);
	DOREPLIFETIME(AProximusGameState, GameStartTime);
	DOREPLIFETIME(AProximusGameState, Team1Score);
	DOREPLIFETIME(AProximusGameState, Team2Score);
	DOREPLIFETIME(AProximusGameState, Team1TowerDestroyed);
	DOREPLIFETIME(AProximusGameState, Team2TowerDestroyed);
	DOREPLIFETIME(AProximusGameState, Team1InhibitorsDestroyed);
	DOREPLIFETIME(AProximusGameState, Team2InhibitorsDestroyed);
	DOREPLIFETIME(AProximusGameState, bGameEnded);
	DOREPLIFETIME(AProximusGameState, WinningTeam);
	DOREPLIFETIME(AProximusGameState, TotalMinionsKilled);
	DOREPLIFETIME(AProximusGameState, TotalHeroKills);
}

// =====================================================
// Passive Gold (Global Drip) 시스템
// =====================================================

void AProximusGameState::StartGoldDrip()
{
	if (!HasAuthority())
	{
		return;
	}

	// 1초마다 골드 지급
	GetWorldTimerManager().SetTimer(
		GoldDripTimerHandle, 
		this, 
		&AProximusGameState::DistributePassiveGold, 
		1.0f, 
		true // 반복
	);
}

void AProximusGameState::StopGoldDrip()
{
	if (!HasAuthority())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(GoldDripTimerHandle);
}

void AProximusGameState::DistributePassiveGold()
{
	if (!HasAuthority())
	{
		return;
	}

	// 게임이 종료되었으면 골드 지급 중지
	if (bGameEnded)
	{
		StopGoldDrip();
		return;
	}

	// 모든 플레이어에게 골드 지급
	for (APlayerState* PS : PlayerArray)
	{
		AProximusPlayerState* ProxPS = Cast<AProximusPlayerState>(PS);
		if (ProxPS)
		{
			if (UProximusGoldComponent* GoldComp = ProxPS->FindComponentByClass<UProximusGoldComponent>())
			{
				GoldComp->AddGold(CurrentGoldPerSecond);
			}
		}
	}
}

void AProximusGameState::UpdateGoldDripRate()
{
	if (!GlobalGoldDripTable)
	{
		return;
	}

	float ElapsedTime = GetGameElapsedTime();

	// DataTable에서 현재 게임 시간에 맞는 골드 지급률 찾기
	TArray<FName> RowNames = GlobalGoldDripTable->GetRowNames();
	
	float NewGoldPerSecond = 1.0f; // 기본값

	for (const FName& RowName : RowNames)
	{
		FProximusGlobalGoldDripData* DripData = GlobalGoldDripTable->FindRow<FProximusGlobalGoldDripData>(RowName, TEXT(""));
		if (DripData && ElapsedTime >= DripData->GameTime)
		{
			NewGoldPerSecond = DripData->GoldPerSecond;
		}
	}

	// 골드 지급률이 변경되었으면 업데이트
	if (CurrentGoldPerSecond != NewGoldPerSecond)
	{
		CurrentGoldPerSecond = NewGoldPerSecond;
		
		// TODO: 골드 지급률 변경 알림 (UI)
		// 예: "5분 경과! 골드 획득량 증가!"
	}
}

// =====================================================
// 게임 시간 관리
// =====================================================

float AProximusGameState::GetGameElapsedTime() const
{
	if (GameStartTime <= 0.0f)
	{
		return 0.0f;
	}

	return GetServerWorldTimeSeconds() - GameStartTime;
}

FString AProximusGameState::GetCurrentGamePhase() const
{
	float ElapsedTime = GetGameElapsedTime();

	if (ElapsedTime < 300.0f) // 0~5분
	{
		return TEXT("Early Game");
	}
	else if (ElapsedTime < 600.0f) // 5~10분
	{
		return TEXT("Mid Game");
	}
	else if (ElapsedTime < 900.0f) // 10~15분
	{
		return TEXT("Late Game");
	}
	else // 15분 이후
	{
		return TEXT("Very Late Game");
	}
}

// =====================================================
// 팀 정보 관리
// =====================================================

int32 AProximusGameState::GetTeamScore(int32 TeamId) const
{
	if (TeamId == 1)
	{
		return Team1Score;
	}
	else if (TeamId == 2)
	{
		return Team2Score;
	}
	return 0;
}

void AProximusGameState::AddTeamScore(int32 TeamId, int32 Amount)
{
	if (!HasAuthority() || Amount <= 0)
	{
		return;
	}

	if (TeamId == 1)
	{
		Team1Score += Amount;
	}
	else if (TeamId == 2)
	{
		Team2Score += Amount;
	}
}

int32 AProximusGameState::GetTeamTowerDestroyed(int32 TeamId) const
{
	if (TeamId == 1)
	{
		return Team1TowerDestroyed;
	}
	else if (TeamId == 2)
	{
		return Team2TowerDestroyed;
	}
	return 0;
}

void AProximusGameState::RecordTowerDestroyed(int32 TeamId)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TeamId == 1)
	{
		Team1TowerDestroyed++;
	}
	else if (TeamId == 2)
	{
		Team2TowerDestroyed++;
	}

	// TODO: 타워 파괴 알림 (전체 플레이어)
}

bool AProximusGameState::IsInhibitorDestroyed(int32 TeamId, int32 LaneIndex) const
{
	if (LaneIndex < 0 || LaneIndex >= 3)
	{
		return false;
	}

	if (TeamId == 1)
	{
		return Team1InhibitorsDestroyed[LaneIndex];
	}
	else if (TeamId == 2)
	{
		return Team2InhibitorsDestroyed[LaneIndex];
	}
	return false;
}

void AProximusGameState::RecordInhibitorDestroyed(int32 TeamId, int32 LaneIndex)
{
	if (!HasAuthority() || LaneIndex < 0 || LaneIndex >= 3)
	{
		return;
	}

	if (TeamId == 1)
	{
		Team1InhibitorsDestroyed[LaneIndex] = true;
	}
	else if (TeamId == 2)
	{
		Team2InhibitorsDestroyed[LaneIndex] = true;
	}

	// TODO: 억제기 파괴 알림 (전체 플레이어)
	// TODO: 슈퍼 미니언 스폰 시작
}

// =====================================================
// 게임 진행 상태
// =====================================================

void AProximusGameState::EndGame(int32 WinnerTeamId)
{
	if (!HasAuthority() || bGameEnded)
	{
		return;
	}

	bGameEnded = true;
	WinningTeam = WinnerTeamId;

	// Passive Gold 지급 중지
	StopGoldDrip();

	// TODO: 승리/패배 UI 표시
	// TODO: 게임 종료 통계 표시
	// TODO: 리플레이 저장
	// TODO: 5초 후 로비로 복귀

	UE_LOG(LogTemp, Log, TEXT("Game Ended! Winner: Team %d"), WinnerTeamId);
}
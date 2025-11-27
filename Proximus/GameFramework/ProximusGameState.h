// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "../AbilitySystem/ProximusLevelTable.h"
#include "ProximusGameState.generated.h"

class UDataTable;

/**
 * Proximus의 GameState
 * 게임 전체 상태 관리 및 Passive Gold 지급
 * 
 * 기능:
 * - Passive Gold (Global Drip) 시스템
 * - 게임 시간에 따른 골드 지급률 변경
 * - 팀 점수 관리
 * - 타워/억제기 파괴 상태 추적
 * - 게임 페이즈 관리 (Early/Mid/Late Game)
 * 
 * TODO:
 * - 팀별 타워/억제기 파괴 상태 UI 연동
 * - 게임 종료 조건 체크
 * - 승리/패배 처리
 * - 리플레이 데이터 기록
 */
UCLASS()
class PROXIMUS_API AProximusGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AProximusGameState();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// =====================================================
	// Passive Gold (Global Drip) 시스템
	// =====================================================

	// 현재 초당 골드 지급률
	UFUNCTION(BlueprintPure, Category = "Proximus|Gold")
	float GetCurrentGoldPerSecond() const { return CurrentGoldPerSecond; }

	// Passive Gold 지급 시작
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gold")
	void StartGoldDrip();

	// Passive Gold 지급 중지
	UFUNCTION(BlueprintCallable, Category = "Proximus|Gold")
	void StopGoldDrip();

protected:
	// 1초마다 호출되어 모든 플레이어에게 골드 지급
	void DistributePassiveGold();

	// 게임 시간에 따라 골드 지급률 업데이트
	void UpdateGoldDripRate();

	// Passive Gold 지급 타이머
	FTimerHandle GoldDripTimerHandle;

	// 현재 초당 골드 지급률
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Gold")
	float CurrentGoldPerSecond;

	// Global Gold Drip DataTable
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DataTables")
	UDataTable* GlobalGoldDripTable;

public:
	// =====================================================
	// 게임 시간 관리
	// =====================================================

	// 게임 시작 후 경과 시간 (초)
	UFUNCTION(BlueprintPure, Category = "Proximus|Time")
	float GetGameElapsedTime() const;

	// 게임 페이즈 가져오기
	UFUNCTION(BlueprintPure, Category = "Proximus|Time")
	FString GetCurrentGamePhase() const;

protected:
	// 게임 시작 시간 기록
	UPROPERTY(Replicated)
	float GameStartTime;

	// =====================================================
	// 팀 정보 관리
	// =====================================================

public:
	// 팀 점수 (킬 수)
	UFUNCTION(BlueprintPure, Category = "Proximus|Team")
	int32 GetTeamScore(int32 TeamId) const;

	// 팀 점수 증가
	UFUNCTION(BlueprintCallable, Category = "Proximus|Team")
	void AddTeamScore(int32 TeamId, int32 Amount);

	// 팀별 타워 파괴 수
	UFUNCTION(BlueprintPure, Category = "Proximus|Team")
	int32 GetTeamTowerDestroyed(int32 TeamId) const;

	// 타워 파괴 기록
	UFUNCTION(BlueprintCallable, Category = "Proximus|Team")
	void RecordTowerDestroyed(int32 TeamId);

	// 팀별 억제기 파괴 상태
	UFUNCTION(BlueprintPure, Category = "Proximus|Team")
	bool IsInhibitorDestroyed(int32 TeamId, int32 LaneIndex) const;

	// 억제기 파괴 기록
	UFUNCTION(BlueprintCallable, Category = "Proximus|Team")
	void RecordInhibitorDestroyed(int32 TeamId, int32 LaneIndex);

protected:
	// 팀 1 점수 (블루팀)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	int32 Team1Score;

	// 팀 2 점수 (레드팀)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	int32 Team2Score;

	// 팀 1 타워 파괴 수
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	int32 Team1TowerDestroyed;

	// 팀 2 타워 파괴 수
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	int32 Team2TowerDestroyed;

	// 팀 1 억제기 파괴 상태 (3개 레인)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	TArray<bool> Team1InhibitorsDestroyed;

	// 팀 2 억제기 파괴 상태 (3개 레인)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Team")
	TArray<bool> Team2InhibitorsDestroyed;

	// =====================================================
	// 게임 진행 상태
	// =====================================================

public:
	// 게임 종료 여부
	UFUNCTION(BlueprintPure, Category = "Proximus|Game")
	bool IsGameEnded() const { return bGameEnded; }

	// 승리 팀 (0 = 진행중, 1 = 팀1 승리, 2 = 팀2 승리)
	UFUNCTION(BlueprintPure, Category = "Proximus|Game")
	int32 GetWinningTeam() const { return WinningTeam; }

	// 게임 종료 처리
	UFUNCTION(BlueprintCallable, Category = "Proximus|Game")
	void EndGame(int32 WinnerTeamId);

protected:
	// 게임 종료 여부
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Game")
	bool bGameEnded;

	// 승리 팀
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Game")
	int32 WinningTeam;

	// =====================================================
	// 통계 및 기록
	// =====================================================

public:
	// 총 미니언 처치 수 (양 팀 합산)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 TotalMinionsKilled;

	// 총 Hero 처치 수 (양 팀 합산)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Proximus|Stats")
	int32 TotalHeroKills;

	// 통계 업데이트
	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	void IncrementMinionKills() { TotalMinionsKilled++; }

	UFUNCTION(BlueprintCallable, Category = "Proximus|Stats")
	void IncrementHeroKills() { TotalHeroKills++; }
};
// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "ProximusCheatManager.generated.h"

UCLASS()
class PROXIMUS_API UProximusCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	// Gold & Experience
	UFUNCTION(Exec)
	void AddGold(int32 Amount);

	UFUNCTION(Exec)
	void AddExp(int32 Amount);

	UFUNCTION(Exec)
	void SetLevel(int32 Level);

	// Hero
	UFUNCTION(Exec)
	void GodMode();

	UFUNCTION(Exec)
	void InfiniteHealth();

	UFUNCTION(Exec)
	void InfiniteMana();

	UFUNCTION(Exec)
	void Teleport(float X, float Y, float Z);

	// Abilities
	UFUNCTION(Exec)
	void MaxAllAbilities();

	UFUNCTION(Exec)
	void ResetCooldowns();

	// Structures
	UFUNCTION(Exec)
	void DestroyNearestTower();

	UFUNCTION(Exec)
	void DestroyAllEnemyTowers();

	UFUNCTION(Exec)
	void DestroyEnemyCore();

	// Minions
	UFUNCTION(Exec)
	void SpawnMinions(int32 Count);

	UFUNCTION(Exec)
	void KillAllMinions();

	// Game
	UFUNCTION(Exec)
	void EndGame(int32 WinningTeam);

	UFUNCTION(Exec)
	void RestartGame();

protected:
	class AProximusHeroBase* GetPlayerHero();
};
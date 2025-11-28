// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ProximusGameMode.generated.h"

class AProximusCore;
class AProximusTower;
class AProximusMinionSpawner;

UCLASS()
class PROXIMUS_API AProximusGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AProximusGameMode();

	virtual void BeginPlay() override;

	// Core destruction
	UFUNCTION(BlueprintCallable, Category = "Game")
	void OnCoreDestroyed(AProximusCore* Core, int32 WinningTeamId);

	UFUNCTION(BlueprintCallable, Category = "Game")
	void EndGame(int32 WinningTeamId);

	// Tower management
	UFUNCTION(BlueprintCallable, Category = "Game")
	void OnTowerDestroyed(AProximusTower* Tower);

	UFUNCTION(BlueprintCallable, Category = "Game")
	void UpdateTowerInvulnerability();

	// Minion spawning
	UFUNCTION(BlueprintCallable, Category = "Game")
	void SpawnAllMinions();

protected:
	// References
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Game|Spawners")
	TArray<AProximusMinionSpawner*> MinionSpawners;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Game|Cores")
	AProximusCore* Team0Core;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Game|Cores")
	AProximusCore* Team1Core;

	UPROPERTY(BlueprintReadOnly, Category = "Game|Towers")
	TArray<AProximusTower*> AllTowers;

	// Game state
	UPROPERTY(BlueprintReadOnly, Category = "Game")
	bool bGameEnded;

	UPROPERTY(BlueprintReadOnly, Category = "Game")
	int32 WinningTeamId;

	// Initialization
	void InitializeGame();
	void FindAllTowers();
};
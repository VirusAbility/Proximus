// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

#include "Proximus/Object/ProximusCore.h"
#include "Proximus/Object/ProximusTower.h"
#include "Proximus/Object/ProximusMinionSpawner.h"

AProximusGameMode::AProximusGameMode()
{
	bGameEnded = false;
	WinningTeamId = -1;
}

void AProximusGameMode::BeginPlay()
{
	Super::BeginPlay();

	InitializeGame();
}

void AProximusGameMode::InitializeGame()
{
	// Find all towers
	FindAllTowers();

	// Update tower invulnerability
	UpdateTowerInvulnerability();

	// Start minion spawning after delay
	FTimerHandle SpawnTimer;
	GetWorldTimerManager().SetTimer(SpawnTimer, this, &AProximusGameMode::SpawnAllMinions, 90.0f, false);

	UE_LOG(LogTemp, Log, TEXT("GameMode initialized. First minion wave in 90 seconds."));
}

void AProximusGameMode::FindAllTowers()
{
	AllTowers.Empty();

	TArray<AActor*> FoundTowers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusTower::StaticClass(), FoundTowers);

	for (AActor* Actor : FoundTowers)
	{
		if (AProximusTower* Tower = Cast<AProximusTower>(Actor))
		{
			AllTowers.Add(Tower);
			Tower->OnTowerDestroyed.AddDynamic(this, &AProximusGameMode::OnTowerDestroyed);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Found %d towers in the map"), AllTowers.Num());
}

void AProximusGameMode::SpawnAllMinions()
{
	for (AProximusMinionSpawner* Spawner : MinionSpawners)
	{
		if (Spawner)
		{
			Spawner->StartSpawning();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("All minion spawners started"));
}

void AProximusGameMode::OnTowerDestroyed(AProximusTower* Tower)
{
	if (!Tower)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("Tower destroyed: %s"), *Tower->GetName());

	// Check if it's an Inhibitor
	if (Tower->GetTowerType() == ETowerType::Inhibitor)
	{
		// Enable super minions for enemy team in this lane
		for (AProximusMinionSpawner* Spawner : MinionSpawners)
		{
			if (Spawner && 
				Spawner->SpawnerLane == Tower->GetTowerLane() &&
				Spawner->TeamId != Tower->GetTeamId())
			{
				Spawner->SetInhibitorDestroyed(true);
				UE_LOG(LogTemp, Log, TEXT("Super minions enabled for spawner: %s"), *Spawner->GetName());
			}
		}

		// Check if all inhibitors are destroyed for this team
		bool bAllInhibitorsDestroyed = true;
		for (AProximusTower* OtherTower : AllTowers)
		{
			if (OtherTower && 
				OtherTower->GetTeamId() == Tower->GetTeamId() &&
				OtherTower->GetTowerType() == ETowerType::Inhibitor &&
				OtherTower->IsAlive())
			{
				bAllInhibitorsDestroyed = false;
				break;
			}
		}

		// Make enemy core vulnerable if all inhibitors down
		if (bAllInhibitorsDestroyed)
		{
			AProximusCore* EnemyCore = (Tower->GetTeamId() == 0) ? Team1Core : Team0Core;
			if (EnemyCore)
			{
				EnemyCore->SetVulnerable(true);
				UE_LOG(LogTemp, Log, TEXT("Core is now vulnerable: Team %d"), (Tower->GetTeamId() == 0) ? 1 : 0);
			}
		}
	}

	// Update tower invulnerability
	UpdateTowerInvulnerability();
}

void AProximusGameMode::UpdateTowerInvulnerability()
{
	for (AProximusTower* Tower : AllTowers)
	{
		if (!Tower || Tower->GetTowerType() == ETowerType::Inhibitor)
		{
			continue;
		}

		// T2 towers are invulnerable while T1 is alive
		if (Tower->GetTowerType() == ETowerType::T2_Inner)
		{
			bool bT1Alive = false;
			for (AProximusTower* OtherTower : AllTowers)
			{
				if (OtherTower &&
					OtherTower->GetTeamId() == Tower->GetTeamId() &&
					OtherTower->GetTowerLane() == Tower->GetTowerLane() &&
					OtherTower->GetTowerType() == ETowerType::T1_Outer &&
					OtherTower->IsAlive())
				{
					bT1Alive = true;
					break;
				}
			}

			Tower->bIsInvulnerable = bT1Alive;
		}
	}
}

void AProximusGameMode::OnCoreDestroyed(AProximusCore* Core, int32 WinningTeam)
{
	if (bGameEnded)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("Core destroyed! Team %d wins!"), WinningTeam);

	EndGame(WinningTeam);
}

void AProximusGameMode::EndGame(int32 WinningTeam)
{
	if (bGameEnded)
	{
		return;
	}

	bGameEnded = true;
	WinningTeamId = WinningTeam;

	// Stop all minion spawners
	for (AProximusMinionSpawner* Spawner : MinionSpawners)
	{
		if (Spawner)
		{
			Spawner->StopSpawning();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Game ended! Team %d wins!"), WinningTeamId);

	// Show victory screen, stats, etc.
	// TODO: Implement game end UI
}
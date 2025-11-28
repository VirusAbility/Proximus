// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusMinionSpawner.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AProximusMinionSpawner::AProximusMinionSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	// Default values
	SpawnerLane = EMinionLane::Middle;
	TeamId = 0;
	SpawnInterval = 30.0f;
	FirstWaveDelay = 90.0f;
	SpawnOffset = 100.0f;

	NormalWave.MeleeCount = 3;
	NormalWave.RangedCount = 3;
	NormalWave.SiegeCount = 0;
	NormalWave.SuperCount = 0;

	SuperWave.MeleeCount = 3;
	SuperWave.RangedCount = 3;
	SuperWave.SiegeCount = 0;
	SuperWave.SuperCount = 2;

	SiegeWaveInterval = 3;

	bIsSpawning = false;
	bInhibitorDestroyed = false;
	CurrentWaveNumber = 0;
	TimeSinceLastSpawn = 0.0f;
}

void AProximusMinionSpawner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusMinionSpawner, bIsSpawning);
	DOREPLIFETIME(AProximusMinionSpawner, bInhibitorDestroyed);
	DOREPLIFETIME(AProximusMinionSpawner, CurrentWaveNumber);
}

void AProximusMinionSpawner::BeginPlay()
{
	Super::BeginPlay();

	ConvertWaypointsFromActors();

	if (HasAuthority())
	{
		// Start spawning after first wave delay
		FTimerHandle FirstWaveTimer;
		GetWorldTimerManager().SetTimer(FirstWaveTimer, this, &AProximusMinionSpawner::StartSpawning, FirstWaveDelay, false);
	}
}

void AProximusMinionSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AProximusMinionSpawner::StartSpawning()
{
	if (!HasAuthority() || bIsSpawning)
	{
		return;
	}

	bIsSpawning = true;

	// Spawn first wave immediately
	SpawnWave();

	// Set up recurring spawn timer
	GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AProximusMinionSpawner::SpawnWave, SpawnInterval, true);
}

void AProximusMinionSpawner::StopSpawning()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsSpawning = false;
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
}

void AProximusMinionSpawner::SpawnWave()
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentWaveNumber++;

	FMinionWaveInfo WaveInfo = GetCurrentWaveInfo();
	int32 SpawnIndex = 0;

	// Spawn Melee Minions
	for (int32 i = 0; i < WaveInfo.MeleeCount; i++)
	{
		if (MeleeMinionClass)
		{
			FVector SpawnLocation = GetSpawnLocation(SpawnIndex++);
			SpawnMinion(MeleeMinionClass, SpawnLocation);
		}
	}

	// Spawn Ranged Minions
	for (int32 i = 0; i < WaveInfo.RangedCount; i++)
	{
		if (RangedMinionClass)
		{
			FVector SpawnLocation = GetSpawnLocation(SpawnIndex++);
			SpawnMinion(RangedMinionClass, SpawnLocation);
		}
	}

	// Spawn Siege Minions
	for (int32 i = 0; i < WaveInfo.SiegeCount; i++)
	{
		if (SiegeMinionClass)
		{
			FVector SpawnLocation = GetSpawnLocation(SpawnIndex++);
			SpawnMinion(SiegeMinionClass, SpawnLocation);
		}
	}

	// Spawn Super Minions
	for (int32 i = 0; i < WaveInfo.SuperCount; i++)
	{
		if (SuperMinionClass)
		{
			FVector SpawnLocation = GetSpawnLocation(SpawnIndex++);
			SpawnMinion(SuperMinionClass, SpawnLocation);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Spawner [%s] spawned wave #%d"), *GetName(), CurrentWaveNumber);
}

void AProximusMinionSpawner::SetInhibitorDestroyed(bool bDestroyed)
{
	if (HasAuthority())
	{
		bInhibitorDestroyed = bDestroyed;
	}
}

void AProximusMinionSpawner::SpawnMinion(TSubclassOf<AProximusMinion> MinionClass, const FVector& SpawnLocation)
{
	if (!MinionClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AProximusMinion* Minion = GetWorld()->SpawnActor<AProximusMinion>(MinionClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

	if (Minion)
	{
		// Set minion properties
		Minion->TeamId = TeamId;
		Minion->MinionLane = SpawnerLane;
		
		if (Minion->TeamComponent)
		{
			Minion->TeamComponent->SetTeamId(TeamId);
		}

		// Set waypoints
		Minion->SetWaypoints(Waypoints);

		UE_LOG(LogTemp, Log, TEXT("Spawned minion: %s at %s"), *Minion->GetName(), *SpawnLocation.ToString());
	}
}

FVector AProximusMinionSpawner::GetSpawnLocation(int32 Index) const
{
	FVector BaseLocation = GetActorLocation();
	FVector RightVector = GetActorRightVector();

	// Offset each minion slightly to the right
	float Offset = (Index - 2) * SpawnOffset;
	return BaseLocation + (RightVector * Offset);
}

void AProximusMinionSpawner::ConvertWaypointsFromActors()
{
	Waypoints.Empty();

	for (AActor* WaypointActor : WaypointActors)
	{
		if (WaypointActor)
		{
			Waypoints.Add(WaypointActor->GetActorLocation());
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Spawner [%s] converted %d waypoints"), *GetName(), Waypoints.Num());
}

FMinionWaveInfo AProximusMinionSpawner::GetCurrentWaveInfo() const
{
	if (IsSuperWave())
	{
		return SuperWave;
	}

	FMinionWaveInfo Wave = NormalWave;

	if (IsSiegeWave())
	{
		Wave.SiegeCount = 1;
	}

	return Wave;
}

bool AProximusMinionSpawner::IsSiegeWave() const
{
	return (CurrentWaveNumber % SiegeWaveInterval) == 0;
}

bool AProximusMinionSpawner::IsSuperWave() const
{
	return bInhibitorDestroyed;
}
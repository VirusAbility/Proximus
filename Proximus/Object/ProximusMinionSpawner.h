// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProximusMinion.h"
#include "ProximusMinionSpawner.generated.h"

/**
 * 미니언 스폰 웨이브 정보
 */
USTRUCT(BlueprintType)
struct FMinionWaveInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MeleeCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RangedCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SiegeCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SuperCount = 0;
};

/**
 * 미니언 스포너
 * - 주기적으로 미니언 웨이브 생성
 * - 레인별 웨이포인트 관리
 * - Inhibitor 파괴 시 슈퍼 미니언 생성
 */
UCLASS()
class PROXIMUS_API AProximusMinionSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AProximusMinionSpawner();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 스폰 제어
	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void StopSpawning();

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void SpawnWave();

	// Inhibitor 상태
	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void SetInhibitorDestroyed(bool bDestroyed);

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	bool IsInhibitorDestroyed() const { return bInhibitorDestroyed; }

protected:
	// 스폰 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Config")
	EMinionLane SpawnerLane;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Config")
	int32 TeamId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Config")
	float SpawnInterval;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Config")
	float FirstWaveDelay;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Config")
	float SpawnOffset;

	// 웨이브 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Waves")
	FMinionWaveInfo NormalWave;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Waves")
	FMinionWaveInfo SuperWave;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Waves")
	int32 SiegeWaveInterval;

	// 미니언 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<AProximusMinion> MeleeMinionClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<AProximusMinion> RangedMinionClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<AProximusMinion> SiegeMinionClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<AProximusMinion> SuperMinionClass;

	// 웨이포인트
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Spawner|Navigation")
	TArray<AActor*> WaypointActors;

	UPROPERTY(BlueprintReadOnly, Category = "Spawner|Navigation")
	TArray<FVector> Waypoints;

	// 상태
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Spawner|State")
	bool bIsSpawning;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Spawner|State")
	bool bInhibitorDestroyed;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Spawner|State")
	int32 CurrentWaveNumber;

	// 타이머
	FTimerHandle SpawnTimerHandle;
	float TimeSinceLastSpawn;

protected:
	// 스폰 로직
	void SpawnMinion(TSubclassOf<AProximusMinion> MinionClass, const FVector& SpawnLocation);
	FVector GetSpawnLocation(int32 Index) const;
	void ConvertWaypointsFromActors();

	// 웨이브 결정
	FMinionWaveInfo GetCurrentWaveInfo() const;
	bool IsSiegeWave() const;
	bool IsSuperWave() const;
};
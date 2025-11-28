// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProximusRespawnComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRespawnStartedSignature, float, RespawnTime);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRespawnCompletedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRespawnTimerUpdatedSignature, float, RemainingTime);

/**
 * 리스폰 컴포넌트
 * - 죽음 후 자동 부활
 * - 레벨 기반 리스폰 시간
 * - 리스폰 지점 관리
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROXIMUS_API UProximusRespawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusRespawnComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 리스폰 제어
	UFUNCTION(BlueprintCallable, Category = "Respawn")
	void StartRespawn();

	UFUNCTION(BlueprintCallable, Category = "Respawn")
	void CancelRespawn();

	UFUNCTION(BlueprintCallable, Category = "Respawn")
	bool IsRespawning() const { return bIsRespawning; }

	UFUNCTION(BlueprintCallable, Category = "Respawn")
	float GetRemainingRespawnTime() const;

	UFUNCTION(BlueprintCallable, Category = "Respawn")
	float GetTotalRespawnTime() const { return RespawnTime; }

	// 리스폰 지점
	UFUNCTION(BlueprintCallable, Category = "Respawn")
	void SetRespawnLocation(const FVector& Location);

	UFUNCTION(BlueprintCallable, Category = "Respawn")
	FVector GetRespawnLocation() const { return RespawnLocation; }

protected:
	// 리스폰 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Respawn|Config")
	float BaseRespawnTime;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Respawn|Config")
	float RespawnTimePerLevel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Respawn|Config")
	float MaxRespawnTime;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Respawn|Config")
	bool bAutoRespawn;

	// 상태
	UPROPERTY(ReplicatedUsing = OnRep_IsRespawning, BlueprintReadOnly, Category = "Respawn|State")
	bool bIsRespawning;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Respawn|State")
	float RespawnTime;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Respawn|State")
	FVector RespawnLocation;

	// 타이머
	float RespawnStartTime;
	FTimerHandle RespawnTimerHandle;

	// 델리게이트
public:
	UPROPERTY(BlueprintAssignable, Category = "Respawn|Events")
	FOnRespawnStartedSignature OnRespawnStarted;

	UPROPERTY(BlueprintAssignable, Category = "Respawn|Events")
	FOnRespawnCompletedSignature OnRespawnCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Respawn|Events")
	FOnRespawnTimerUpdatedSignature OnRespawnTimerUpdated;

protected:
	// 리스폰 로직
	void PerformRespawn();
	float CalculateRespawnTime() const;

	// 리플리케이션
	UFUNCTION()
	void OnRep_IsRespawning();

	// 네트워크
	UFUNCTION(Server, Reliable)
	void ServerStartRespawn();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayRespawnEffects();

	// Health Component 이벤트
	UFUNCTION()
	void OnOwnerDeath(AActor* Instigator);
};
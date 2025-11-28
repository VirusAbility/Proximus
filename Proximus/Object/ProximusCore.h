// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "ProximusCore.generated.h"

class UAbilitySystemComponent;
class UProximusAttributeSet;
class UProximusHealthComponent;
class UProximusTeamComponent;
class USphereComponent;
class UGameplayEffect;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCoreDestroyedSignature, AProximusCore*, Core, int32, WinningTeamId);

/**
 * 코어 (승리 조건)
 * - 팀의 메인 베이스
 * - 파괴 시 게임 종료
 * - Inhibitor가 파괴될 때까지 공격 불가
 * - 주기적 AoE 데미지
 */
UCLASS()
class PROXIMUS_API AProximusCore : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public:	
	AProximusCore();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// 코어 정보
	UFUNCTION(BlueprintCallable, Category = "Core")
	int32 GetTeamId() const;

	UFUNCTION(BlueprintCallable, Category = "Core")
	bool IsAlive() const { return bIsAlive; }

	UFUNCTION(BlueprintCallable, Category = "Core")
	bool IsVulnerable() const { return bIsVulnerable; }

	// 코어 상태
	UFUNCTION(BlueprintCallable, Category = "Core")
	void SetVulnerable(bool bVulnerable);

	UFUNCTION(BlueprintCallable, Category = "Core")
	void DestroyCore(AActor* Destroyer);

protected:
	// 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UProximusAttributeSet* AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UProximusHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UProximusTeamComponent* TeamComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* AoEDamageSphere;

	// 코어 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Config")
	int32 TeamId;

	// AoE 데미지 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Combat")
	float AoEDamageRadius;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Combat")
	float AoEDamageInterval;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Combat")
	float AoEBaseDamage;

	// Gameplay Effects
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Core|Abilities")
	TSubclassOf<UGameplayEffect> CoreAoEDamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Core|Abilities")
	TSubclassOf<UGameplayEffect> CoreInvulnerabilityEffect;

	// 상태
	UPROPERTY(ReplicatedUsing = OnRep_IsAlive, BlueprintReadOnly, Category = "Core|State")
	bool bIsAlive;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Core|State")
	bool bIsVulnerable;

	// AoE 데미지
	float LastAoEDamageTime;
	TArray<AActor*> EnemiesInRange;

	// 델리게이트
public:
	UPROPERTY(BlueprintAssignable, Category = "Core|Events")
	FOnCoreDestroyedSignature OnCoreDestroyed;

protected:
	// 초기화
	void InitializeAttributes();
	void InitializeAbilities();

	// AoE 데미지
	void UpdateAoEDamage(float DeltaTime);
	void ApplyAoEDamage();
	void DetectEnemiesInRange();

	// 감지
	UFUNCTION()
	void OnAoESphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnAoESphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 체력 관련
	UFUNCTION()
	void OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator);

	UFUNCTION()
	void OnDeath(AActor* Instigator);

	// 리플리케이션
	UFUNCTION()
	void OnRep_IsAlive();

	// 네트워크
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayDestructionEffects();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayAoEDamageEffects();
};
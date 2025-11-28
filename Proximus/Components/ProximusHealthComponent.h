// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProximusHealthComponent.generated.h"

class UAbilitySystemComponent;
class UProximusAttributeSet;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHealthChangedSignature, float, NewHealth, float, MaxHealth, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathSignature, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnReviveSignature);

/**
 * 체력 관리 컴포넌트
 * - GAS AttributeSet과 연동
 * - 체력 변화 모니터링
 * - 죽음/부활 처리
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROXIMUS_API UProximusHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusHealthComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 체력 정보
	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Health")
	bool IsAlive() const { return bIsAlive; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	bool IsDead() const { return !bIsAlive; }

	// 체력 조작
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetHealth(float NewHealth);

	UFUNCTION(BlueprintCallable, Category = "Health")
	void ModifyHealth(float Delta, AActor* Instigator = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Health")
	void Heal(float Amount, AActor* Instigator = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Health")
	void Damage(float Amount, AActor* Instigator = nullptr);

	// 죽음/부활
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Kill(AActor* Instigator = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Health")
	void Revive();

	// 델리게이트
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnDeathSignature OnDeath;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnReviveSignature OnRevive;

protected:
	// 컴포넌트 참조
	UPROPERTY()
	UAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY()
	const UProximusAttributeSet* AttributeSet;

	// 상태
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	bool bIsAlive;

	// GAS 콜백
	void HealthChanged(const FOnAttributeChangeData& Data);
	void MaxHealthChanged(const FOnAttributeChangeData& Data);

	// 초기화
	void InitializeWithAbilitySystem(UAbilitySystemComponent* ASC);
	void UninitializeFromAbilitySystem();

	// 죽음 처리
	void HandleDeath(AActor* Instigator);
};
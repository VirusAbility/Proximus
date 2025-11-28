// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProximusTeamComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTeamChangedSignature, int32, OldTeamId, int32, NewTeamId);

/**
 * 팀 컴포넌트
 * - 액터의 팀 소속 관리
 * - 아군/적군 판별
 * - 팀 색상 설정
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROXIMUS_API UProximusTeamComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UProximusTeamComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	// 팀 ID
	UFUNCTION(BlueprintCallable, Category = "Team")
	int32 GetTeamId() const { return TeamId; }

	UFUNCTION(BlueprintCallable, Category = "Team")
	void SetTeamId(int32 NewTeamId);

	// 팀 비교
	UFUNCTION(BlueprintCallable, Category = "Team")
	bool IsSameTeam(const UProximusTeamComponent* OtherTeam) const;

	UFUNCTION(BlueprintCallable, Category = "Team")
	bool IsSameTeam(int32 OtherTeamId) const;

	UFUNCTION(BlueprintCallable, Category = "Team")
	bool IsEnemyTeam(const UProximusTeamComponent* OtherTeam) const;

	UFUNCTION(BlueprintCallable, Category = "Team")
	bool IsEnemyTeam(int32 OtherTeamId) const;

	// 팀 색상
	UFUNCTION(BlueprintCallable, Category = "Team")
	FLinearColor GetTeamColor() const;

	UFUNCTION(BlueprintCallable, Category = "Team")
	static FLinearColor GetTeamColorStatic(int32 TeamIdValue);

protected:
	// 팀 ID (-1 = 중립, 0 = Team 0, 1 = Team 1, etc)
	UPROPERTY(ReplicatedUsing = OnRep_TeamId, EditAnywhere, BlueprintReadWrite, Category = "Team")
	int32 TeamId;

	// 팀 색상 맵
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Team")
	TMap<int32, FLinearColor> TeamColors;

	// 델리게이트
public:
	UPROPERTY(BlueprintAssignable, Category = "Team")
	FOnTeamChangedSignature OnTeamChanged;

protected:
	// 리플리케이션
	UFUNCTION()
	void OnRep_TeamId(int32 OldTeamId);

	// 초기화
	void InitializeTeamColors();
};
// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusTeamComponent.h"
#include "Net/UnrealNetwork.h"

UProximusTeamComponent::UProximusTeamComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	// Default team ID (-1 = Neutral)
	TeamId = -1;

	// Initialize default team colors
	InitializeTeamColors();
}

void UProximusTeamComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UProximusTeamComponent, TeamId);
}

void UProximusTeamComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UProximusTeamComponent::SetTeamId(int32 NewTeamId)
{
	if (TeamId == NewTeamId)
	{
		return;
	}

	int32 OldTeamId = TeamId;
	TeamId = NewTeamId;

	// Broadcast team changed event
	OnTeamChanged.Broadcast(OldTeamId, NewTeamId);

	UE_LOG(LogTemp, Log, TEXT("[%s] Team changed from %d to %d"), 
		*GetOwner()->GetName(), OldTeamId, NewTeamId);
}

bool UProximusTeamComponent::IsSameTeam(const UProximusTeamComponent* OtherTeam) const
{
	if (!OtherTeam)
	{
		return false;
	}

	// Neutral team (-1) is never considered same team
	if (TeamId == -1 || OtherTeam->TeamId == -1)
	{
		return false;
	}

	return TeamId == OtherTeam->TeamId;
}

bool UProximusTeamComponent::IsSameTeam(int32 OtherTeamId) const
{
	// Neutral team (-1) is never considered same team
	if (TeamId == -1 || OtherTeamId == -1)
	{
		return false;
	}

	return TeamId == OtherTeamId;
}

bool UProximusTeamComponent::IsEnemyTeam(const UProximusTeamComponent* OtherTeam) const
{
	if (!OtherTeam)
	{
		return false;
	}

	// Neutral team (-1) is considered enemy to everyone
	if (TeamId == -1 || OtherTeam->TeamId == -1)
	{
		return true;
	}

	return TeamId != OtherTeam->TeamId;
}

bool UProximusTeamComponent::IsEnemyTeam(int32 OtherTeamId) const
{
	// Neutral team (-1) is considered enemy to everyone
	if (TeamId == -1 || OtherTeamId == -1)
	{
		return true;
	}

	return TeamId != OtherTeamId;
}

FLinearColor UProximusTeamComponent::GetTeamColor() const
{
	return GetTeamColorStatic(TeamId);
}

FLinearColor UProximusTeamComponent::GetTeamColorStatic(int32 TeamIdValue)
{
	switch (TeamIdValue)
	{
	case -1:  // Neutral
		return FLinearColor(1.0f, 1.0f, 1.0f, 1.0f); // White
	case 0:   // Team 0
		return FLinearColor(0.0f, 0.5f, 1.0f, 1.0f); // Blue
	case 1:   // Team 1
		return FLinearColor(1.0f, 0.2f, 0.0f, 1.0f); // Red
	case 2:   // Team 2 (for future modes)
		return FLinearColor(0.0f, 1.0f, 0.0f, 1.0f); // Green
	case 3:   // Team 3 (for future modes)
		return FLinearColor(1.0f, 1.0f, 0.0f, 1.0f); // Yellow
	default:
		return FLinearColor(1.0f, 1.0f, 1.0f, 1.0f); // White
	}
}

void UProximusTeamComponent::OnRep_TeamId(int32 OldTeamId)
{
	OnTeamChanged.Broadcast(OldTeamId, TeamId);
}

void UProximusTeamComponent::InitializeTeamColors()
{
	TeamColors.Empty();

	TeamColors.Add(-1, FLinearColor(1.0f, 1.0f, 1.0f, 1.0f)); // Neutral: White
	TeamColors.Add(0, FLinearColor(0.0f, 0.5f, 1.0f, 1.0f));  // Team 0: Blue
	TeamColors.Add(1, FLinearColor(1.0f, 0.2f, 0.0f, 1.0f));  // Team 1: Red
	TeamColors.Add(2, FLinearColor(0.0f, 1.0f, 0.0f, 1.0f));  // Team 2: Green
	TeamColors.Add(3, FLinearColor(1.0f, 1.0f, 0.0f, 1.0f));  // Team 3: Yellow
}
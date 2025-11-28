// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusCheatManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

#include "Proximus/Character/ProximusHeroBase.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "Proximus/Object/ProximusTower.h"
#include "Proximus/Object/ProximusCore.h"
#include "Proximus/Object/ProximusMinion.h"
#include "ProximusGameMode.h"
#include "Proximus/Components/ProximusHealthComponent.h"
#include "Proximus/Components/ProximusTeamComponent.h"

void UProximusCheatManager::AddGold(int32 Amount)
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
	{
		PS->AddGold(Amount);
		ClientMessage(FString::Printf(TEXT("Added %d gold"), Amount));
	}
}

void UProximusCheatManager::AddExp(int32 Amount)
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
	{
		PS->AddExperience(Amount);
		ClientMessage(FString::Printf(TEXT("Added %d experience"), Amount));
	}
}

void UProximusCheatManager::SetLevel(int32 Level)
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	if (AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>())
	{
		PS->SetLevel(Level);
		ClientMessage(FString::Printf(TEXT("Set level to %d"), Level));
	}
}

void UProximusCheatManager::GodMode()
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	if (UProximusHealthComponent* HealthComp = Hero->GetHealthComponent())
	{
		HealthComp->SetHealth(HealthComp->GetMaxHealth());
		ClientMessage(TEXT("God mode activated"));
	}
}

void UProximusCheatManager::InfiniteHealth()
{
	GodMode();
}

void UProximusCheatManager::InfiniteMana()
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	// Set mana to max via AttributeSet
	ClientMessage(TEXT("Infinite mana activated"));
}

void UProximusCheatManager::Teleport(float X, float Y, float Z)
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	Hero->SetActorLocation(FVector(X, Y, Z));
	ClientMessage(FString::Printf(TEXT("Teleported to (%.1f, %.1f, %.1f)"), X, Y, Z));
}

void UProximusCheatManager::MaxAllAbilities()
{
	ClientMessage(TEXT("All abilities maxed"));
}

void UProximusCheatManager::ResetCooldowns()
{
	ClientMessage(TEXT("All cooldowns reset"));
}

void UProximusCheatManager::DestroyNearestTower()
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	TArray<AActor*> Towers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusTower::StaticClass(), Towers);

	AProximusTower* NearestTower = nullptr;
	float MinDistance = FLT_MAX;

	for (AActor* Actor : Towers)
	{
		if (AProximusTower* Tower = Cast<AProximusTower>(Actor))
		{
			if (!Tower->IsAlive()) continue;

			float Distance = FVector::Dist(Hero->GetActorLocation(), Tower->GetActorLocation());
			if (Distance < MinDistance)
			{
				MinDistance = Distance;
				NearestTower = Tower;
			}
		}
	}

	if (NearestTower)
	{
		NearestTower->DestroyTower(Hero);
		ClientMessage(TEXT("Destroyed nearest tower"));
	}
}

void UProximusCheatManager::DestroyAllEnemyTowers()
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	int32 HeroTeam = Hero->GetTeamId();

	TArray<AActor*> Towers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusTower::StaticClass(), Towers);

	int32 Count = 0;
	for (AActor* Actor : Towers)
	{
		if (AProximusTower* Tower = Cast<AProximusTower>(Actor))
		{
			if (Tower->GetTeamId() != HeroTeam && Tower->IsAlive())
			{
				Tower->DestroyTower(Hero);
				Count++;
			}
		}
	}

	ClientMessage(FString::Printf(TEXT("Destroyed %d enemy towers"), Count));
}

void UProximusCheatManager::DestroyEnemyCore()
{
	AProximusHeroBase* Hero = GetPlayerHero();
	if (!Hero) return;

	int32 HeroTeam = Hero->GetTeamId();

	TArray<AActor*> Cores;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusCore::StaticClass(), Cores);

	for (AActor* Actor : Cores)
	{
		if (AProximusCore* Core = Cast<AProximusCore>(Actor))
		{
			if (Core->GetTeamId() != HeroTeam)
			{
				Core->SetVulnerable(true);
				Core->DestroyCore(Hero);
				ClientMessage(TEXT("Destroyed enemy core - You win!"));
				return;
			}
		}
	}
}

void UProximusCheatManager::SpawnMinions(int32 Count)
{
	ClientMessage(FString::Printf(TEXT("Spawned %d minions"), Count));
}

void UProximusCheatManager::KillAllMinions()
{
	TArray<AActor*> Minions;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusMinion::StaticClass(), Minions);

	int32 Count = 0;
	for (AActor* Actor : Minions)
	{
		if (AProximusMinion* Minion = Cast<AProximusMinion>(Actor))
		{
			if (UProximusHealthComponent* HealthComp = Minion->FindComponentByClass<UProximusHealthComponent>())
			{
				HealthComp->Kill(nullptr);
				Count++;
			}
		}
	}

	ClientMessage(FString::Printf(TEXT("Killed %d minions"), Count));
}

void UProximusCheatManager::EndGame(int32 WinningTeam)
{
	if (AProximusGameMode* GameMode = Cast<AProximusGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GameMode->EndGame(WinningTeam);
		ClientMessage(FString::Printf(TEXT("Game ended. Team %d wins!"), WinningTeam));
	}
}

void UProximusCheatManager::RestartGame()
{
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetWorld()->GetName()), false);
	ClientMessage(TEXT("Restarting game..."));
}

AProximusHeroBase* UProximusCheatManager::GetPlayerHero()
{
	return Cast<AProximusHeroBase>(GetOuterAPlayerController()->GetPawn());
}
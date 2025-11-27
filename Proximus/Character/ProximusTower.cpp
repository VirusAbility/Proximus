// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusTower.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "Proximus/Components/ProximusGoldComponent.h"
#include "Proximus/GameFramework/ProximusGameState.h"
#include "ProximusHeroBase.h"
#include "ProximusMinion.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"

AProximusTower::AProximusTower()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// 메시 컴포넌트
	TowerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TowerMesh"));
	RootComponent = TowerMesh;
	TowerMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	TowerMesh->SetCollisionResponseToAllChannels(ECR_Block);

	// 공격 범위 컴포넌트 (디버그용)
	AttackRangeSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AttackRangeSphere"));
	AttackRangeSphere->SetupAttachment(RootComponent);
	AttackRangeSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 기본 스탯
	TowerType = ETowerType::T1Tower;
	TeamId = 1;
	LaneIndex = 1;
	MaxHealth = 3000.0f;
	CurrentHealth = MaxHealth;
	AttackDamage = 150.0f;
	AttackSpeed = 1.0f;
	AttackRange = 800.0f;
	PhysicalArmor = 50.0f;
	EnergyArmor = 50.0f;

	bIsInvulnerable = false;
	ProtectingTower = nullptr;
	CurrentTarget = nullptr;
	bIsDestroyed = false;
	LastAttackTime = 0.0f;
}

void AProximusTower::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	AttackRangeSphere->SetSphereRadius(AttackRange);

	// 무적 상태 체크
	if (HasAuthority())
	{
		UpdateInvulnerability();
	}
}

void AProximusTower::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 서버에서만 전투 로직 실행
	if (HasAuthority() && !bIsDestroyed)
	{
		UpdateCombat(DeltaTime);
	}
}

void AProximusTower::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusTower, TeamId);
	DOREPLIFETIME(AProximusTower, CurrentHealth);
	DOREPLIFETIME(AProximusTower, bIsInvulnerable);
	DOREPLIFETIME(AProximusTower, CurrentTarget);
	DOREPLIFETIME(AProximusTower, bIsDestroyed);
}

float AProximusTower::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDestroyed || !HasAuthority())
	{
		return 0.0f;
	}

	// 무적 상태면 데미지 안받음
	if (bIsInvulnerable)
	{
		// TODO: 무적 이펙트 표시
		return 0.0f;
	}

	// 방어력 적용 (간단한 계산)
	float DamageReduction = 100.0f / (100.0f + PhysicalArmor);
	float FinalDamage = DamageAmount * DamageReduction;

	// 데미지 적용
	CurrentHealth -= FinalDamage;

	// 공격자를 타겟으로 설정
	if (DamageCauser && !CurrentTarget)
	{
		SetTarget(DamageCauser);
	}

	// 파괴 체크
	if (CurrentHealth <= 0.0f)
	{
		CurrentHealth = 0.0f;
		DestroyTower(EventInstigator);
	}

	return FinalDamage;
}

// =====================================================
// 무적 시스템
// =====================================================

void AProximusTower::UpdateInvulnerability()
{
	if (!HasAuthority())
	{
		return;
	}

	// 보호하는 타워가 있고, 그 타워가 살아있으면 무적
	if (ProtectingTower && ProtectingTower->IsValidLowLevel() && !ProtectingTower->IsDestroyed())
	{
		bIsInvulnerable = true;
	}
	else
	{
		bIsInvulnerable = false;
	}
}

// =====================================================
// 전투
// =====================================================

void AProximusTower::UpdateCombat(float DeltaTime)
{
	// 타겟이 유효한지 체크
	if (CurrentTarget && IsValid(CurrentTarget))
	{
		// 타겟이 범위 내에 있는지 체크
		float DistanceToTarget = FVector::Dist(GetActorLocation(), CurrentTarget->GetActorLocation());
		if (DistanceToTarget > AttackRange)
		{
			// 범위를 벗어나면 타겟 해제
			CurrentTarget = nullptr;
		}
		else
		{
			// 공격
			float CurrentTime = GetWorld()->GetTimeSeconds();
			if (CurrentTime - LastAttackTime >= (1.0f / AttackSpeed))
			{
				Attack();
				LastAttackTime = CurrentTime;
			}
		}
	}

	// 타겟이 없으면 새로운 타겟 찾기
	if (!CurrentTarget)
	{
		CurrentTarget = FindBestTarget();
	}
}

AActor* AProximusTower::FindBestTarget()
{
	TArray<AActor*> PotentialTargets;

	// 범위 내의 모든 Hero 찾기
	TArray<AActor*> FoundHeroes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusHeroBase::StaticClass(), FoundHeroes);

	for (AActor* Actor : FoundHeroes)
	{
		AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor);
		if (!Hero || Hero->IsDead())
		{
			continue;
		}

		// 같은 팀은 무시
		AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>();
		if (PS && PS->GetTeamId() == TeamId)
		{
			continue;
		}

		// 범위 체크
		float Distance = FVector::Dist(GetActorLocation(), Actor->GetActorLocation());
		if (Distance <= AttackRange)
		{
			PotentialTargets.Add(Actor);
		}
	}

	// Hero가 있으면 가장 가까운 Hero 공격
	if (PotentialTargets.Num() > 0)
	{
		AActor* NearestHero = nullptr;
		float NearestDistance = FLT_MAX;

		for (AActor* Target : PotentialTargets)
		{
			float Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				NearestHero = Target;
			}
		}

		return NearestHero;
	}

	// Hero가 없으면 미니언 찾기
	TArray<AActor*> FoundMinions;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusMinion::StaticClass(), FoundMinions);

	for (AActor* Actor : FoundMinions)
	{
		AProximusMinion* Minion = Cast<AProximusMinion>(Actor);
		if (!Minion || Minion->IsDead())
		{
			continue;
		}

		// 같은 팀은 무시
		if (Minion->TeamId == TeamId)
		{
			continue;
		}

		// 범위 체크
		float Distance = FVector::Dist(GetActorLocation(), Actor->GetActorLocation());
		if (Distance <= AttackRange)
		{
			PotentialTargets.Add(Actor);
		}
	}

	// 가장 가까운 미니언 공격
	if (PotentialTargets.Num() > 0)
	{
		AActor* NearestMinion = nullptr;
		float NearestDistance = FLT_MAX;

		for (AActor* Target : PotentialTargets)
		{
			float Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				NearestMinion = Target;
			}
		}

		return NearestMinion;
	}

	return nullptr;
}

void AProximusTower::SetTarget(AActor* NewTarget)
{
	CurrentTarget = NewTarget;
}

void AProximusTower::Attack()
{
	if (!CurrentTarget || !HasAuthority())
	{
		return;
	}

	// 데미지 적용
	FDamageEvent DamageEvent;
	CurrentTarget->TakeDamage(AttackDamage, DamageEvent, nullptr, this);

	// TODO: 공격 이펙트 (발사체 또는 레이저)
	// TODO: 공격 사운드
}

// =====================================================
// 파괴
// =====================================================

void AProximusTower::DestroyTower(AController* Destroyer)
{
	if (bIsDestroyed || !HasAuthority())
	{
		return;
	}

	bIsDestroyed = true;

	// 골드/경험치 보상 지급
	if (Destroyer)
	{
		AProximusPlayerState* DestroyerPS = Destroyer->GetPlayerState<AProximusPlayerState>();
		if (DestroyerPS && DestroyerPS->GoldComponent)
		{
			// 타워 타입을 FName으로 변환
			FName TowerTypeName = NAME_None;
			switch (TowerType)
			{
				case ETowerType::T1Tower: TowerTypeName = TEXT("T1Tower"); break;
				case ETowerType::T2Tower: TowerTypeName = TEXT("T2Tower"); break;
				case ETowerType::Inhibitor: TowerTypeName = TEXT("Inhibitor"); break;
				case ETowerType::Core: TowerTypeName = TEXT("Core"); break;
			}

			// 구조물 파괴 보상 (팀 전체 + 라스트힛 보너스)
			DestroyerPS->GoldComponent->ProcessStructureDestroyBounty(TowerTypeName, GetActorLocation());
		}
	}

	// GameState에 타워 파괴 기록
	if (AProximusGameState* GS = GetWorld()->GetGameState<AProximusGameState>())
	{
		// 상대 팀 타워 파괴 수 증가
		int32 DestroyerTeamId = 0;
		if (Destroyer)
		{
			AProximusPlayerState* PS = Destroyer->GetPlayerState<AProximusPlayerState>();
			if (PS)
			{
				DestroyerTeamId = PS->GetTeamId();
				GS->AddTeamScore(DestroyerTeamId, 1);
			}
		}

		GS->RecordTowerDestroyed(TeamId);

		// 억제기 파괴면 특별 처리
		if (TowerType == ETowerType::Inhibitor)
		{
			GS->RecordInhibitorDestroyed(TeamId, LaneIndex);
			// TODO: 슈퍼 미니언 스폰 시작
		}

		// 코어 파괴면 게임 종료
		if (TowerType == ETowerType::Core)
		{
			GS->EndGame(DestroyerTeamId);
		}
	}

	// TODO: 파괴 애니메이션
	// TODO: 파괴 이펙트/사운드
	// TODO: 메시 숨기기 또는 파괴된 모델로 교체

	// 5초 후 제거 (또는 계속 유지)
	// SetLifeSpan(5.0f);
}
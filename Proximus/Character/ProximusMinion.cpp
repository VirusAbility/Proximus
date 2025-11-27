// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusMinion.h"
#include "Proximus/Player/ProximusPlayerState.h"
#include "Proximus/Components/ProximusGoldComponent.h"
#include "Proximus/GameFramework/ProximusGameState.h"
#include "ProximusHeroBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "AIController.h"

AProximusMinion::AProximusMinion()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// 기본 스탯
	MinionType = EMinionType::MeleeLane;
	TeamId = 1;
	MaxHealth = 500.0f;
	CurrentHealth = MaxHealth;
	AttackDamage = 20.0f;
	AttackSpeed = 1.0f;
	AttackRange = 150.0f;
	MovementSpeed = 325.0f;
	DetectionRadius = 800.0f;
	ChaseRadius = 1500.0f;

	CurrentTarget = nullptr;
	CurrentWaypointIndex = 0;
	bIsDead = false;
	LastAttackTime = 0.0f;

	// 미니언은 컨트롤러 회전을 따르지 않음
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;
}

void AProximusMinion::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	SpawnLocation = GetActorLocation();

	// 이동 속도 설정
	GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;

	// AI Controller 자동 빙의
	if (HasAuthority())
	{
		SpawnDefaultController();
	}
}

void AProximusMinion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 서버에서만 AI 실행
	if (HasAuthority() && !bIsDead)
	{
		UpdateAI(DeltaTime);
	}
}

void AProximusMinion::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusMinion, TeamId);
	DOREPLIFETIME(AProximusMinion, CurrentHealth);
	DOREPLIFETIME(AProximusMinion, CurrentTarget);
	DOREPLIFETIME(AProximusMinion, CurrentWaypointIndex);
	DOREPLIFETIME(AProximusMinion, bIsDead);
}

float AProximusMinion::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || !HasAuthority())
	{
		return 0.0f;
	}

	// 데미지 적용
	CurrentHealth -= DamageAmount;

	// 공격자를 타겟으로 설정
	if (DamageCauser && !CurrentTarget)
	{
		SetTarget(DamageCauser);
	}

	// 죽음 체크
	if (CurrentHealth <= 0.0f)
	{
		CurrentHealth = 0.0f;
		Die(EventInstigator);
	}

	return DamageAmount;
}

// =====================================================
// AI 행동
// =====================================================

void AProximusMinion::UpdateAI(float DeltaTime)
{
	if (bIsDead)
	{
		return;
	}

	// 1. 타겟이 있으면 추격 및 공격
	if (CurrentTarget && IsValid(CurrentTarget))
	{
		// 타겟이 죽었는지 체크
		AProximusHeroBase* HeroTarget = Cast<AProximusHeroBase>(CurrentTarget);
		if (HeroTarget && HeroTarget->IsDead())
		{
			CurrentTarget = nullptr;
			return;
		}

		float DistanceToTarget = FVector::Dist(GetActorLocation(), CurrentTarget->GetActorLocation());

		// 추격 범위를 벗어나면 타겟 해제
		if (DistanceToTarget > ChaseRadius)
		{
			CurrentTarget = nullptr;
			ReturnToPath();
			return;
		}

		// 공격 범위 내에 있으면 공격
		if (DistanceToTarget <= AttackRange)
		{
			// 공격 쿨다운 체크
			float CurrentTime = GetWorld()->GetTimeSeconds();
			if (CurrentTime - LastAttackTime >= (1.0f / AttackSpeed))
			{
				Attack();
				LastAttackTime = CurrentTime;
			}

			// 이동 중지
			if (AAIController* AI = Cast<AAIController>(GetController()))
			{
				AI->StopMovement();
			}
		}
		else
		{
			// 타겟 추격
			ChaseTarget();
		}
	}
	// 2. 타겟이 없으면 적 탐색
	else
	{
		AActor* NearestEnemy = FindNearestEnemy();
		if (NearestEnemy)
		{
			SetTarget(NearestEnemy);
		}
		else
		{
			// 웨이포인트로 이동
			MoveToNextWaypoint();
		}
	}
}

AActor* AProximusMinion::FindNearestEnemy()
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AProximusHeroBase::StaticClass(), FoundActors);

	AActor* NearestEnemy = nullptr;
	float NearestDistance = DetectionRadius;

	for (AActor* Actor : FoundActors)
	{
		// 같은 팀은 무시
		AProximusHeroBase* Hero = Cast<AProximusHeroBase>(Actor);
		if (!Hero || Hero->IsDead())
		{
			continue;
		}

		AProximusPlayerState* PS = Hero->GetPlayerState<AProximusPlayerState>();
		if (PS && PS->GetTeamId() == TeamId)
		{
			continue;
		}

		// 거리 체크
		float Distance = FVector::Dist(GetActorLocation(), Actor->GetActorLocation());
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			NearestEnemy = Actor;
		}
	}

	// TODO: 적 미니언도 타겟으로 설정
	// TODO: 타워도 타겟으로 설정

	return NearestEnemy;
}

void AProximusMinion::SetTarget(AActor* NewTarget)
{
	CurrentTarget = NewTarget;
}

// =====================================================
// 전투
// =====================================================

void AProximusMinion::Attack()
{
	if (!CurrentTarget || !HasAuthority())
	{
		return;
	}

	// 데미지 적용
	FDamageEvent DamageEvent;
	CurrentTarget->TakeDamage(AttackDamage, DamageEvent, GetController(), this);

	// TODO: 공격 애니메이션 재생
	// TODO: 공격 이펙트/사운드
}

// =====================================================
// 이동
// =====================================================

void AProximusMinion::MoveToNextWaypoint()
{
	if (Waypoints.Num() == 0)
	{
		return;
	}

	AAIController* AI = Cast<AAIController>(GetController());
	if (!AI)
	{
		return;
	}

	// 현재 웨이포인트가 유효한지 체크
	if (CurrentWaypointIndex >= Waypoints.Num())
	{
		CurrentWaypointIndex = Waypoints.Num() - 1;
	}

	AActor* TargetWaypoint = Waypoints[CurrentWaypointIndex];
	if (!TargetWaypoint)
	{
		return;
	}

	// 웨이포인트에 도달했는지 체크
	float DistanceToWaypoint = FVector::Dist(GetActorLocation(), TargetWaypoint->GetActorLocation());
	if (DistanceToWaypoint < 100.0f)
	{
		// 다음 웨이포인트로
		CurrentWaypointIndex++;
		if (CurrentWaypointIndex >= Waypoints.Num())
		{
			// 마지막 웨이포인트 도달
			// TODO: 적 코어 공격
			CurrentWaypointIndex = Waypoints.Num() - 1;
		}
	}
	else
	{
		// 웨이포인트로 이동
		AI->MoveToLocation(TargetWaypoint->GetActorLocation());
	}
}

void AProximusMinion::ChaseTarget()
{
	if (!CurrentTarget)
	{
		return;
	}

	AAIController* AI = Cast<AAIController>(GetController());
	if (!AI)
	{
		return;
	}

	AI->MoveToActor(CurrentTarget, AttackRange * 0.8f);
}

void AProximusMinion::ReturnToPath()
{
	// 가장 가까운 웨이포인트 찾기
	if (Waypoints.Num() == 0)
	{
		return;
	}

	float NearestDistance = FLT_MAX;
	int32 NearestIndex = 0;

	for (int32 i = 0; i < Waypoints.Num(); i++)
	{
		if (!Waypoints[i])
		{
			continue;
		}

		float Distance = FVector::Dist(GetActorLocation(), Waypoints[i]->GetActorLocation());
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			NearestIndex = i;
		}
	}

	CurrentWaypointIndex = NearestIndex;
}

// =====================================================
// 죽음
// =====================================================

void AProximusMinion::Die(AController* Killer)
{
	if (bIsDead || !HasAuthority())
	{
		return;
	}

	bIsDead = true;

	// 이동 중지
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->DisableMovement();

	// 골드/경험치 보상 지급
	if (Killer)
	{
		AProximusPlayerState* KillerPS = Killer->GetPlayerState<AProximusPlayerState>();
		if (KillerPS && KillerPS->GoldComponent)
		{
			// 미니언 타입을 FName으로 변환
			FName MinionTypeName = NAME_None;
			switch (MinionType)
			{
				case EMinionType::MeleeLane: MinionTypeName = TEXT("MeleeLane"); break;
				case EMinionType::RangedLane: MinionTypeName = TEXT("RangedLane"); break;
				case EMinionType::SiegeLane: MinionTypeName = TEXT("SiegeLane"); break;
				case EMinionType::SuperLane: MinionTypeName = TEXT("SuperLane"); break;
				case EMinionType::JungleSmall: MinionTypeName = TEXT("JungleSmall"); break;
				case EMinionType::JungleMedium: MinionTypeName = TEXT("JungleMedium"); break;
				case EMinionType::JungleLarge: MinionTypeName = TEXT("JungleLarge"); break;
				case EMinionType::JungleBuff: MinionTypeName = TEXT("JungleBuff"); break;
				case EMinionType::JungleBoss: MinionTypeName = TEXT("JungleBoss"); break;
			}

			// 보상 지급 (라스트힛 + 경험치 공유)
			KillerPS->GoldComponent->ProcessMinionKillBounty(MinionTypeName, GetActorLocation());
		}
	}

	// GameState 통계 업데이트
	if (AProximusGameState* GS = GetWorld()->GetGameState<AProximusGameState>())
	{
		GS->IncrementMinionKills();
	}

	// TODO: 죽음 애니메이션 재생
	// TODO: 죽음 이펙트/사운드

	// 5초 후 제거
	SetLifeSpan(5.0f);
}
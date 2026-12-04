#include "Enemies/EnemyAIController.h"

#include "Components/CapsuleComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Coordination/EnemyRoleStand.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyPositioning.h"
#include "Engine/World.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "TypicalShooter.h"

AEnemyAIController::AEnemyAIController()
{
	StateTreeAI = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTreeAI"));
	StateTreeAI->SetStartLogicAutomatically(false);
	Random.GenerateNewSeed();
}

void AEnemyAIController::UpdateTarget()
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	AActor* NewTarget = Director ? Director->FindTargetFor(GetPawn()) : nullptr;
	if (NewTarget != Target || GetFocusActor() != NewTarget)
	{
		Target = NewTarget;
		if (Target)
		{
			SetFocus(Target);
		}
		else
		{
			ClearFocus(EAIFocusPriority::Gameplay);
		}
		if (AEnemyCharacter* Enemy = GetEnemy())
		{
			Enemy->SetHasTarget(Target != nullptr);
		}
	}
}

void AEnemyAIController::UpdateFire()
{
	if (AEnemyCharacter* Enemy = GetEnemy())
	{
		// The group's attack token first: an enemy without it holds fire even when it sees the target.
		Enemy->SetFiring(HasAttackToken() && Enemy->CanAttack(Target));
	}
}

bool AEnemyAIController::UpdatePosition(const FEnemyStandSettings& Settings)
{
	const AEnemyCharacter* Enemy = GetEnemy();
	if (!Enemy || !Target)
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bMoving = GetMoveStatus() == EPathFollowingStatus::Moving;
	// An arc waypoint is only a step on the way: pick the next one before arriving, so the enemy keeps running.
	const bool bNearWaypoint = !MoveGoal.Equals(StandPoint, 1.f)
		&& FVector::Dist2D(Enemy->GetActorLocation(), MoveGoal) < Settings.AcceptanceRadius + 150.f;
	if (bMoving && !bNearWaypoint && Now - LastStandChoiceTime < Settings.RepathInterval)
	{
		return false;
	}

	FEnemyStandQuery Query;
	Query.Self = Enemy->GetActorLocation();
	Query.Target = Target->GetActorLocation();
	Query.MinDistance = Settings.MinDistance;
	Query.MaxDistance = FMath::Max(Settings.MinDistance, Settings.MaxDistance);
	Query.JitterDegrees = Settings.JitterDegrees;
	Query.FlankDegrees = Settings.FlankDegrees;
	Query.bHasLineOfSight = Enemy->CanShootAt(Target);
	ApplyCoordination(Query);
	LastStandChoiceTime = Now;
	if (!EnemyPositioning::ChooseReachableStandPoint(Query, Random, [this](FVector& Point) { return AcceptStandPoint(Point); }, StandPoint))
	{
		if (bMoving)
		{
			StopMovement(); // reached the band on the way
		}
		return false;
	}
	MoveGoal = ChooseMoveGoal(Query, Settings);
	MoveToStandPoint(Settings);
	return true;
}

FVector AEnemyAIController::ChooseMoveGoal(const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings) const
{
	// Around the target along the band rather than through it: the next arc waypoint (a smaller step if that one has no
	// room), the stand point itself when it is close around the target or no waypoint fits.
	FEnemyArcQuery Arc;
	Arc.Self = Query.Self;
	Arc.Target = Query.Target;
	Arc.Goal = StandPoint;
	Arc.MinDistance = Query.MinDistance;
	Arc.MaxDistance = Query.MaxDistance;
	for (const float Step : {Settings.ArcStepDegrees, 0.5f * Settings.ArcStepDegrees})
	{
		Arc.MaxStepDegrees = Step;
		FVector Waypoint = EnemyPositioning::NextArcWaypoint(Arc);
		if (Waypoint.Equals(StandPoint, 1.f) || AcceptStandPoint(Waypoint))
		{
			return Waypoint;
		}
	}
	return StandPoint;
}

bool AEnemyAIController::AcceptStandPoint(FVector& Point) const
{
	bool bOnNavmesh = false;
	if (!ProjectToNavigation(Point, bOnNavmesh))
	{
		return false;
	}
	const ACharacter* Enemy = GetEnemy();
	if (!Enemy)
	{
		return true;
	}
	// Room for the capsule (plus a margin) around the point: a point hugging a wall lets the enemy wedge itself into it.
	// A navmesh point lies on the floor; without nav data the point is at the enemy's own (capsule centre) height.
	const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Centre = (bOnNavmesh ? Point + FVector(0.f, 0.f, HalfHeight) : Point) + FVector(0.f, 0.f, 10.f);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() + 10.f, HalfHeight - 10.f);
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyStandClearance), false, Enemy);
	return !GetWorld()->OverlapAnyTestByObjectType(Centre, FQuat::Identity, Objects, Shape, Params);
}

bool AEnemyAIController::ProjectToNavigation(FVector& Point, bool& bOutOnNavmesh) const
{
	bOutOnNavmesh = false;
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || !Nav->GetDefaultNavDataInstance())
	{
		return true; // no nav data (tests): straight-line moves, any point goes
	}
	// Small horizontal extent: a point outside the arena must not snap back to its edge.
	FNavLocation Projected;
	if (!Nav->ProjectPointToNavigation(Point, Projected, FVector(50.f, 50.f, 300.f)))
	{
		return false;
	}
	Point = Projected.Location;
	bOutOnNavmesh = true;
	return true;
}


void AEnemyAIController::MoveToStandPoint(const FEnemyStandSettings& Settings)
{
	// Navmesh path when there is one; straight line otherwise (no navigation data, tests).
	const EPathFollowingRequestResult::Type Result =
		MoveToLocation(MoveGoal, Settings.AcceptanceRadius, true, true, true, true);
	if (Result == EPathFollowingRequestResult::Failed)
	{
		const EPathFollowingRequestResult::Type Straight = MoveToLocation(MoveGoal, Settings.AcceptanceRadius, true, false, false, true);
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: no navmesh path to %s, straight move: %d"), *GetNameSafe(GetPawn()),
			*MoveGoal.ToCompactString(), int32(Straight));
	}
}

bool AEnemyAIController::GetCoordinatedRole(EEnemyRole& OutRole) const
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	const FEnemyAssignment* Assignment = Director && GetEnemy() ? Director->GetAssignment(GetEnemy()) : nullptr;
	if (Assignment)
	{
		OutRole = Assignment->Role;
	}
	return Assignment != nullptr;
}

TArray<FName> AEnemyAIController::GetActiveStateNames() const
{
	return StateTreeAI->GetActiveStateNames();
}

bool AEnemyAIController::HasAttackToken() const
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	return Director && Director->HasAttackToken(GetEnemy());
}

void AEnemyAIController::ReleaseAttackToken()
{
	// The StateTree stops (and the shoot task exits) also while garbage collection destroys this controller and its
	// world: the director is gone then, and so are the tokens.
	if (IsUnreachable() || HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed))
	{
		return;
	}
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown)
	{
		return;
	}
	if (UEnemyDirectorSubsystem* Director = World->GetSubsystem<UEnemyDirectorSubsystem>())
	{
		Director->ReleaseAttackToken(GetEnemy());
	}
}

void AEnemyAIController::ApplyCoordination(FEnemyStandQuery& Query) const
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	const AEnemyCharacter* Enemy = GetEnemy();
	const FEnemyAssignment* Assignment = Director && Enemy ? Director->GetAssignment(Enemy) : nullptr;
	if (!Assignment)
	{
		return; // not coordinated: the task's own band, the enemy's own side
	}
	EnemyRoleStand::FInput Input;
	Input.Role = Assignment->Role;
	Input.bHasToken = Director->HasAttackToken(Enemy);
	Input.Band = Enemy->GetRoleBand(Assignment->Role);
	Input.SectorYaw = Assignment->SectorYaw;
	Input.SectorHalfWidth = Assignment->SectorHalfWidth;
	Input.MinSeparation = GetDefault<UEnemyCoordinationSettings>()->Sectors.MinSeparation;
	EnemyRoleStand::Apply(Query, Input);
}

void AEnemyAIController::StopCombat()
{
	ReleaseAttackToken();
	if (AEnemyCharacter* Enemy = GetEnemy())
	{
		Enemy->SetFiring(false);
		Enemy->SetHasTarget(false);
	}
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	Target = nullptr;
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (Behavior)
	{
		StateTreeAI->SetStateTree(Behavior);
		StateTreeAI->StartLogic();
	}
}

void AEnemyAIController::OnUnPossess()
{
	StateTreeAI->StopLogic(TEXT("Unpossessed"));
	Super::OnUnPossess();
}

AEnemyCharacter* AEnemyAIController::GetEnemy() const
{
	return Cast<AEnemyCharacter>(GetPawn());
}

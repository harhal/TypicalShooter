// AEnemyAIController: walking to the stand point and holding it (enemy tactics R1, R2). A new stand point is picked only
// for a reason from EnemyReposition::Decide; the reason and the state are kept for the debug drawing and the log.

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/World.h"
#include "Navigation/PathFollowingComponent.h"
#include "TypicalShooter.h"

namespace EnemyAIControllerHold
{
	TOptional<EEnemyRole> RoleOf(const AEnemyAIController& Controller)
	{
		EEnemyRole CoordinatedRole;
		return Controller.GetCoordinatedRole(CoordinatedRole) ? TOptional<EEnemyRole>(CoordinatedRole) : TOptional<EEnemyRole>();
	}
}

bool AEnemyAIController::UpdatePosition(const FEnemyStandSettings& Settings)
{
	if (!GetEnemy() || !Target)
	{
		TacticalState = EEnemyTacticalState::Idle;
		return false;
	}
	if (GetEnemy()->IsStaggered())
	{
		HoldStaggered();
		return false;
	}
	if (GetEnemy()->IsAttackLocked())
	{
		InterruptMove(); // the type's attack moves the body (a crouch, a lunge, the pause after it)
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	TrackRetreat();
	TrackFire();
	const FEnemyStandQuery Query = MakeStandQuery(Settings);
	TrackSight(Query.bHasLineOfSight, Now);
	TrackFlank(Now);
	AdvanceMove(Query, Settings, Now);

	const EEnemyRepositionReason Reason =
		EnemyReposition::Decide(MakeRepositionInput(Query, Now), GetDefault<UEnemyCoordinationSettings>()->Reposition);
	// While walking the target keeps moving too: act on a soft reason at most every RepathInterval.
	const bool bThrottled = bHasStandPoint && !bArrived && !EnemyReposition::IsUrgent(Reason)
		&& Now - LastStandChoiceTime < Settings.RepathInterval;
	if (Reason == EEnemyRepositionReason::None || bThrottled)
	{
		UpdateCoverPose(Settings);
		return false;
	}
	return PickStandPoint(Query, Settings, Reason, Now);
}

FEnemyStandQuery AEnemyAIController::MakeStandQuery(const FEnemyStandSettings& Settings) const
{
	const AEnemyCharacter* Enemy = GetEnemy();
	FEnemyStandQuery Query;
	Query.Self = Enemy->GetActorLocation();
	Query.Target = Target->GetActorLocation();
	Query.MinDistance = Settings.MinDistance;
	Query.MaxDistance = FMath::Max(Settings.MinDistance, Settings.MaxDistance);
	Query.JitterDegrees = Settings.JitterDegrees;
	Query.SweepStepDegrees = GetDefault<UEnemyCoordinationSettings>()->Placement.SweepStepDegrees;
	Query.FlankDegrees = Settings.FlankDegrees;
	Query.bHasLineOfSight = Enemy->CanShootAt(Target);
	ApplyCoordination(Query);
	ApplyRetreat(Query);
	return Query;
}

void AEnemyAIController::TrackRetreat()
{
	const bool bNow = GetEnemy()->IsRetreating();
	bWoundPending |= bNow && !bRetreating;
	bRetreating = bNow;
}

void AEnemyAIController::ApplyRetreat(FEnemyStandQuery& Query) const
{
	if (!bRetreating)
	{
		return;
	}
	// The far edge of the role's whole band (not the near half a waiting pressure enemy keeps to).
	EEnemyRole CoordinatedRole;
	const FEnemyDistanceBand Band = GetCoordinatedRole(CoordinatedRole) ? GetEnemy()->GetRoleBand(CoordinatedRole)
		: FEnemyDistanceBand(Query.MinDistance, Query.MaxDistance);
	const FEnemyDistanceBand Retreat = EnemyThreat::RetreatBand(Band, GetDefault<UEnemyCoordinationSettings>()->Threat.RetreatBandShare);
	Query.MinDistance = Retreat.Min;
	Query.MaxDistance = Retreat.Max;
}

void AEnemyAIController::TrackSight(const bool bSees, const double Now)
{
	if (bSeesTarget && !bSees)
	{
		LostSightSince = Now;
	}
	bSeesTarget = bSees;
}

void AEnemyAIController::AdvanceMove(const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings, const double Now)
{
	if (!bHasStandPoint || bArrived)
	{
		return;
	}
	if (bMoveInterrupted)
	{
		bMoveInterrupted = false;
		MoveGoal = ChooseMoveGoal(Query, Settings);
		MoveToStandPoint(Settings);
		return;
	}
	const bool bMoving = GetMoveStatus() == EPathFollowingStatus::Moving;
	const bool bOnArc = !MoveGoal.Equals(StandPoint, 1.f);
	// An arc waypoint is only a step on the way: pick the next one before arriving, so the enemy keeps running.
	const bool bNearWaypoint = bOnArc && FVector::Dist2D(Query.Self, MoveGoal) < Settings.AcceptanceRadius + GetDefault<UEnemyCoordinationSettings>()->Placement.WaypointLead;
	if (bOnArc && (bNearWaypoint || !bMoving))
	{
		MoveGoal = ChooseMoveGoal(Query, Settings);
		MoveToStandPoint(Settings);
		return;
	}
	if (!bMoving)
	{
		bArrived = true;
		ArrivedTime = Now;
		TacticalState = bInCover ? EEnemyTacticalState::InCover : EEnemyTacticalState::Holding;
	}
}

FEnemyRepositionInput AEnemyAIController::MakeRepositionInput(const FEnemyStandQuery& Query, const double Now) const
{
	FEnemyRepositionInput Input;
	Input.bHasStandPoint = bHasStandPoint;
	Input.bProvisional = !StandRole.IsSet() && EnemyAIControllerHold::RoleOf(*this).IsSet();
	Input.bArrived = bArrived;
	Input.ArrivedTime = ArrivedTime;
	Input.Now = Now;
	Input.Band = {Query.MinDistance, Query.MaxDistance};
	Input.StandPointDistance = FVector::Dist2D(StandPoint, Query.Target);
	Input.bSeesTarget = bSeesTarget;
	Input.LostSightSince = LostSightSince;
	Input.bStaggered = bStaggerPending;
	Input.bWounded = bWoundPending;
	Input.bUnderFire = IsUnderFireReaction();
	Input.bCoverDestroyed = IsCoverLost();
	Input.bInCover = bInCover;
	Input.bCoverFlanked = IsCoverFlanked(Now);
	// A cover spot was chosen with the sector in its score: only a new role moves it.
	Input.bAssignmentChanged = EnemyAIControllerHold::RoleOf(*this) != StandRole || (!bInCover && IsStandPointOutsideSector(Query));
	return Input;
}

bool AEnemyAIController::IsStandPointOutsideSector(const FEnemyStandQuery& Query) const
{
	if (!Query.SectorYaw.IsSet() || !Query.bSectorRequiredToStay)
	{
		return false;
	}
	const FVector Offset = StandPoint - Query.Target;
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X));
	return FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Query.SectorYaw.GetValue())) > Query.SectorHalfWidth;
}

bool AEnemyAIController::PickStandPoint(const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings,
	const EEnemyRepositionReason Reason, const double Now)
{
	LastRepositionReason = Reason;
	LastStandChoiceTime = Now;
	bStaggerPending = false;
	bWoundPending = false; // the new point already keeps to the retreat band
	SeenInCoverSince.Reset();
	bUnderFireHandled |= GetEnemy()->IsUnderFire(); // this choice already looks for cover if the fire calls for it
	bHasStandPoint = true;
	StandRole = EnemyAIControllerHold::RoleOf(*this);
	if (!bSeesTarget)
	{
		LostSightSince = Now; // give the new point time to bring the target into view
	}
	FVector Point;
	ReleaseCover();
	if (WantsCover() && TryCoverPoint(Query, Point))
	{
		StartMoveTo(Point, Query, Settings, Reason);
		return true;
	}
	if (!EnemyPositioning::ChooseReachableStandPoint(Query, Random, [this](FVector& Candidate) { return AcceptStandPoint(Candidate); }, Point))
	{
		HoldHere(Now); // where it stands is good, or nothing better is reachable
		return false;
	}
	StartMoveTo(Point, Query, Settings, Reason);
	return true;
}

void AEnemyAIController::StartMoveTo(const FVector& Point, const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings,
	const EEnemyRepositionReason Reason)
{
	StandPoint = Point;
	MoveGoal = ChooseMoveGoal(Query, Settings);
	bArrived = false;
	bMoveInterrupted = false;
	TacticalState = bRetreating ? EEnemyTacticalState::Retreating : EEnemyTacticalState::Moving;
	MoveToStandPoint(Settings);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: %s, new %s %s"), *GetNameSafe(GetPawn()),
		*EnemyTacticalState::Describe(TacticalState, Reason), bInCover ? TEXT("cover spot") : TEXT("stand point"),
		*StandPoint.ToCompactString());
}

void AEnemyAIController::HoldHere(const double Now)
{
	if (GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		StopMovement();
	}
	StandPoint = MoveGoal = GetEnemy()->GetActorLocation();
	bArrived = true;
	ArrivedTime = Now;
	TacticalState = EEnemyTacticalState::Holding;
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: %s, holds where it stands"), *GetNameSafe(GetPawn()),
		*EnemyTacticalState::Describe(TacticalState, LastRepositionReason));
}

bool AEnemyAIController::StandStaggered()
{
	const bool bStaggered = GetEnemy() && GetEnemy()->IsStaggered();
	if (bStaggered)
	{
		HoldStaggered();
	}
	return bStaggered;
}

void AEnemyAIController::HoldStaggered()
{
	if (TacticalState == EEnemyTacticalState::Staggered)
	{
		return;
	}
	StopMovement();
	ReleaseAttackToken();
	TacticalState = EEnemyTacticalState::Staggered;
	bStaggerPending = true;
	bArrived = false;
}

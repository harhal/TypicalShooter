// AEnemyAIController: hiding and peeking in cover (enemy tactics R10). Settled at its cover spot without the token the
// enemy is hidden - crouched behind a half cover, at its spot behind a full one. With the token and a peek point that
// sees the target it peeks - stands up behind a half cover, steps to the peek point past a full one's edge - and only
// then fires (UpdateFire). The director asks CanAttackFromPosition, so a hidden enemy still gets tokens.

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Cover/EnemyCoverChoice.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/World.h"
#include "Navigation/PathFollowingComponent.h"

bool AEnemyAIController::CanAttackFromPosition(const AActor* InTarget) const
{
	const AEnemyCharacter* Enemy = GetEnemy();
	if (!Enemy || !InTarget)
	{
		return false;
	}
	return IsSettledInCover() ? FindVisiblePeek(InTarget) != INDEX_NONE : Enemy->CanAttack(InTarget);
}

int32 AEnemyAIController::FindVisiblePeek(const AActor* InTarget) const
{
	FVector Eyes;
	FRotator EyesRotation;
	InTarget->GetActorEyesViewPoint(Eyes, EyesRotation);
	return EnemyCoverChoice::FindVisiblePeek(*GetWorld(), CoverSpot, Eyes, GetEnemy(), InTarget,
		GetDefault<UEnemyCoordinationSettings>()->CoverScore);
}

void AEnemyAIController::UpdateCoverPose(const FEnemyStandSettings& Settings)
{
	AEnemyCharacter* Enemy = GetEnemy();
	if (!IsSettledInCover() || !Enemy || !Target)
	{
		return;
	}
	const int32 Peek = HasAttackToken() ? FindVisiblePeek(Target) : INDEX_NONE;
	if (CoverSpot.bLow)
	{
		if (Peek != INDEX_NONE)
		{
			Enemy->UnCrouch();
		}
		else
		{
			Enemy->Crouch();
		}
		TacticalState = Peek != INDEX_NONE ? EEnemyTacticalState::Peeking : EEnemyTacticalState::InCover;
		return;
	}
	// Full cover: step out to the peek point and back behind the edge.
	const FVector Goal = Peek != INDEX_NONE ? CoverSpot.PeekPoints[Peek] : CoverSpot.Location;
	const bool bThere = FVector::Dist2D(Enemy->GetActorLocation(), Goal) <= GetMoveAcceptanceRadius(Settings) + GetDefault<UEnemyCoordinationSettings>()->Placement.ArrivalTolerance;
	if (!bThere && (GetMoveStatus() != EPathFollowingStatus::Moving || !MoveGoal.Equals(Goal, 1.f)))
	{
		MoveGoal = Goal;
		MoveToStandPoint(Settings);
	}
	TacticalState = Peek != INDEX_NONE && bThere ? EEnemyTacticalState::Peeking : EEnemyTacticalState::InCover;
}

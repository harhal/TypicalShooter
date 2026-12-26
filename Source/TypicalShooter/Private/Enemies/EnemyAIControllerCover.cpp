// AEnemyAIController: taking cover (enemy tactics R4, R7-R9). The class's CoverUse for the coordinated role decides
// whether a new stand point should be a cover spot (EnemyCoverChoice over the registry); a hit out of cover without a
// token is an urgent reason to look for one; a broken cover is an urgent reason to leave it.

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Cover/EnemyCoverChoice.h"
#include "Enemies/Cover/EnemyCoverSubsystem.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/World.h"
#include "TypicalShooter.h"

EEnemyCoverUse AEnemyAIController::GetCoverUse() const
{
	EEnemyRole CoordinatedRole;
	const AEnemyCharacter* Enemy = GetEnemy();
	return Enemy && GetCoordinatedRole(CoordinatedRole) ? Enemy->CoverUse.Get(CoordinatedRole) : EEnemyCoverUse::Never;
}

bool AEnemyAIController::WantsCover() const
{
	const AEnemyCharacter* Enemy = GetEnemy();
	const bool bThreatened = Enemy && (Enemy->IsUnderFire() || bRetreating);
	return EnemyCoverUse::WantsCover(GetCoverUse(), bThreatened);
}

bool AEnemyAIController::IsUnderFireReaction() const
{
	return !bInCover && !bUnderFireHandled && !HasAttackToken() && GetEnemy()->IsUnderFire()
		&& GetCoverUse() != EEnemyCoverUse::Never;
}

void AEnemyAIController::TrackFire()
{
	if (!GetEnemy()->IsUnderFire())
	{
		bUnderFireHandled = false;
	}
}

bool AEnemyAIController::TryCoverPoint(const FEnemyStandQuery& Query, FVector& OutPoint)
{
	UEnemyCoverSubsystem* Registry = GetWorld()->GetSubsystem<UEnemyCoverSubsystem>();
	if (!Registry)
	{
		return false;
	}
	FEnemyCoverRequest Request;
	Request.Self = Query.Self;
	Request.Target = Query.Target;
	FRotator EyesRotation;
	Target->GetActorEyesViewPoint(Request.TargetEyes, EyesRotation);
	Request.MinDistance = Query.MinDistance;
	Request.MaxDistance = Query.MaxDistance;
	Request.SectorYaw = Query.SectorYaw;
	Request.TargetActor = Target;
	Request.bHighOnly = GetEnemy()->CoverUse.bHighOnly;
	const TOptional<FEnemyCoverCandidate> Best =
		EnemyCoverChoice::FindBest(*GetWorld(), GetEnemy(), Request, GetDefault<UEnemyCoordinationSettings>()->CoverScore);
	if (!Best.IsSet() || !Registry->Reserve(Best->Handle, GetEnemy()))
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: no cover spot in %.0f-%.0f of %d free"), *GetNameSafe(GetPawn()),
			Request.MinDistance, Request.MaxDistance, Registry->GetFreeSpots(GetEnemy()).Num());
		return false;
	}
	OutPoint = Best->Spot.Location;
	CoverSpot = Best->Spot;
	bInCover = true;
	return true;
}

void AEnemyAIController::ReleaseCover()
{
	if (UEnemyCoverSubsystem* Registry = GetWorld() ? GetWorld()->GetSubsystem<UEnemyCoverSubsystem>() : nullptr)
	{
		Registry->Release(GetPawn());
	}
	bInCover = false;
	if (AEnemyCharacter* Enemy = GetEnemy(); Enemy && Enemy->bIsCrouched)
	{
		Enemy->UnCrouch();
	}
}

void AEnemyAIController::TrackFlank(const double Now)
{
	// Peeking it is exposed on purpose; only a hidden enemy can be flanked.
	const AEnemyCharacter* Enemy = GetEnemy();
	if (!IsSettledInCover() || TacticalState != EEnemyTacticalState::InCover || !Enemy || !Target)
	{
		SeenInCoverSince.Reset();
		return;
	}
	FVector TargetEyes, EnemyEyes;
	FRotator Rotation;
	Target->GetActorEyesViewPoint(TargetEyes, Rotation);
	Enemy->GetActorEyesViewPoint(EnemyEyes, Rotation);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyCoverFlank), false, Enemy);
	Params.AddIgnoredActor(Target);
	const bool bSeen = !GetWorld()->LineTraceTestByChannel(TargetEyes, EnemyEyes, ECC_Visibility, Params);
	if (!bSeen)
	{
		SeenInCoverSince.Reset();
	}
	else if (!SeenInCoverSince.IsSet())
	{
		SeenInCoverSince = Now;
	}
}

bool AEnemyAIController::IsCoverFlanked(const double Now) const
{
	return SeenInCoverSince.IsSet() && Now - *SeenInCoverSince >= GetDefault<UEnemyCoordinationSettings>()->Threat.FlankedTime;
}

bool AEnemyAIController::IsCoverLost() const
{
	const UEnemyCoverSubsystem* Registry = GetWorld()->GetSubsystem<UEnemyCoverSubsystem>();
	return bInCover && (!Registry || !Registry->IsReservationValid(GetEnemy()));
}

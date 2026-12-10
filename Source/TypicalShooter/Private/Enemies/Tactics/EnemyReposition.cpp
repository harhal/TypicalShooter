#include "Enemies/Tactics/EnemyReposition.h"

namespace EnemyReposition::Private
{
	EEnemyRepositionReason UrgentReason(const FEnemyRepositionInput& Input)
	{
		if (Input.bStaggered)
		{
			return EEnemyRepositionReason::Staggered;
		}
		if (Input.bCoverDestroyed)
		{
			return EEnemyRepositionReason::CoverDestroyed;
		}
		if (Input.bWounded)
		{
			return EEnemyRepositionReason::Wounded;
		}
		if (Input.bUnderFire)
		{
			return EEnemyRepositionReason::UnderFire;
		}
		return Input.bCoverFlanked ? EEnemyRepositionReason::CoverFlanked : EEnemyRepositionReason::None;
	}

	bool IsOutOfBand(const FEnemyRepositionInput& Input, const FEnemyRepositionSettings& Settings)
	{
		return Input.StandPointDistance < Input.Band.Min - Settings.BandTolerance
			|| Input.StandPointDistance > Input.Band.Max + Settings.BandTolerance;
	}

	EEnemyRepositionReason SoftReason(const FEnemyRepositionInput& Input, const FEnemyRepositionSettings& Settings)
	{
		if (Input.bAssignmentChanged)
		{
			return EEnemyRepositionReason::AssignmentChanged;
		}
		if (IsOutOfBand(Input, Settings))
		{
			return EEnemyRepositionReason::OutOfBand;
		}
		const bool bLostSight = !Input.bInCover && !Input.bSeesTarget && Input.Now - Input.LostSightSince >= Settings.LostSightTime;
		return bLostSight ? EEnemyRepositionReason::LostSight : EEnemyRepositionReason::None;
	}
}

EEnemyRepositionReason EnemyReposition::Decide(const FEnemyRepositionInput& Input, const FEnemyRepositionSettings& Settings)
{
	if (!Input.bHasStandPoint)
	{
		return EEnemyRepositionReason::NoStandPoint;
	}
	const EEnemyRepositionReason Urgent = Private::UrgentReason(Input);
	if (Urgent != EEnemyRepositionReason::None)
	{
		return Urgent;
	}
	if (Input.bProvisional)
	{
		return EEnemyRepositionReason::AssignmentChanged;
	}
	const bool bHolding = Input.bArrived && Input.Now - Input.ArrivedTime < Settings.MinHoldTime;
	return bHolding ? EEnemyRepositionReason::None : Private::SoftReason(Input, Settings);
}

bool EnemyReposition::IsUrgent(const EEnemyRepositionReason Reason)
{
	return Reason == EEnemyRepositionReason::Staggered || Reason == EEnemyRepositionReason::CoverDestroyed
		|| Reason == EEnemyRepositionReason::Wounded || Reason == EEnemyRepositionReason::UnderFire
		|| Reason == EEnemyRepositionReason::CoverFlanked;
}

FString EnemyReposition::GetReasonName(const EEnemyRepositionReason Reason)
{
	return StaticEnum<EEnemyRepositionReason>()->GetNameStringByValue(int64(Reason));
}

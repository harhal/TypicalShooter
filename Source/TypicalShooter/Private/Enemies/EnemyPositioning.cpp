#include "Enemies/EnemyPositioning.h"

namespace EnemyPositioning::Private
{
	/** Horizontal direction from the target to the enemy; a random one when they stand on the same spot. */
	FVector AwayFromTarget(const FEnemyStandQuery& Query, FRandomStream& Random)
	{
		const FVector Away = (Query.Self - Query.Target).GetSafeNormal2D();
		return Away.IsNearlyZero() ? FVector(1.f, 0.f, 0.f).RotateAngleAxis(360.f * Random.FRand(), FVector::UpVector) : Away;
	}

	/** The sector's direction when the coordinator gave one, otherwise away from the target. */
	FVector BaseDirection(const FEnemyStandQuery& Query, FRandomStream& Random)
	{
		return Query.SectorYaw.IsSet()
			? FVector(1.f, 0.f, 0.f).RotateAngleAxis(Query.SectorYaw.GetValue(), FVector::UpVector)
			: AwayFromTarget(Query, Random);
	}

	bool IsInsideSector(const FEnemyStandQuery& Query)
	{
		if (!Query.SectorYaw.IsSet())
		{
			return true;
		}
		const FVector Offset = Query.Self - Query.Target;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X));
		return FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Query.SectorYaw.GetValue())) <= Query.SectorHalfWidth;
	}

	bool ShouldStay(const FEnemyStandQuery& Query)
	{
		const float Distance = FVector::Dist2D(Query.Self, Query.Target);
		return Query.bHasLineOfSight && Distance >= Query.MinDistance && Distance <= Query.MaxDistance
			&& (!Query.bSectorRequiredToStay || IsInsideSector(Query));
	}

	/** The preferred distance from the target. */
	float StandRadius(const FEnemyStandQuery& Query)
	{
		return Query.bHasLineOfSight ? 0.5f * (Query.MinDistance + Query.MaxDistance) : Query.MinDistance;
	}

	/** Point at Radius from the target in Direction turned by Degrees, at the enemy's height. */
	FVector PointAt(const FEnemyStandQuery& Query, const FVector& Direction, const float Degrees, const float Radius)
	{
		FVector Point = Query.Target + Direction.RotateAngleAxis(Degrees, FVector::UpVector) * Radius;
		Point.Z = Query.Self.Z;
		return Point;
	}

	/**
	 * Within a sector the turn stays inside it, minus half the angle MinSeparation spans at Radius: points of
	 * two neighbouring sectors then never come closer than MinSeparation.
	 */
	float SectorTurnLimit(const FEnemyStandQuery& Query, const float Radius)
	{
		const float SafeRadius = FMath::Max(Radius, 1.f);
		const float SeparationHalfAngle = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Query.MinSeparation / (2.f * SafeRadius), 0.f, 1.f)));
		return FMath::Max(0.f, Query.SectorHalfWidth - SeparationHalfAngle);
	}

	float RandomTurn(const FEnemyStandQuery& Query, FRandomStream& Random)
	{
		float MaxTurn = Query.bHasLineOfSight ? Query.JitterDegrees : Query.FlankDegrees;
		if (Query.SectorYaw.IsSet())
		{
			MaxTurn = FMath::Min(MaxTurn, SectorTurnLimit(Query, StandRadius(Query)));
		}
		return Random.FRandRange(-MaxTurn, MaxTurn);
	}

	/**
	 * The point at the enemy's height, then the same place at the target's: below a platform the first one is inside it, where
	 * there is a navmesh but no room, and the enemy would hold on below a target it cannot reach.
	 */
	bool AcceptAtEitherHeight(const FEnemyStandQuery& Query, TFunctionRef<bool(FVector&)> Accept, FVector& Point)
	{
		FVector AtTarget(Point.X, Point.Y, Query.Target.Z);
		if (Accept(Point))
		{
			return true;
		}
		const bool bAccepted = Accept(AtTarget);
		Point = bAccepted ? AtTarget : Point;
		return bAccepted;
	}

	/**
	 * A point inside the sector: at the preferred distance and Turn first, then at the other distances of the band and turns
	 * of the sector. Near a wall the middle of the band is often blocked while its near part is free.
	 */
	bool FindInSector(const FEnemyStandQuery& Query, const FVector& Direction, const float Turn, TFunctionRef<bool(FVector&)> Accept,
		FVector& OutPoint)
	{
		const float Middle = 0.5f * (Query.MinDistance + Query.MaxDistance);
		for (const float Radius : {StandRadius(Query), Middle, 0.5f * (Query.MinDistance + Middle), Query.MinDistance, 0.5f * (Middle + Query.MaxDistance)})
		{
			const float Limit = SectorTurnLimit(Query, Radius);
			for (const float Candidate : {FMath::Clamp(Turn, -Limit, Limit), 0.f, 0.5f * Limit, -0.5f * Limit, Limit, -Limit})
			{
				FVector Point = PointAt(Query, Direction, Candidate, Radius);
				if (AcceptAtEitherHeight(Query, Accept, Point))
				{
					OutPoint = Point;
					return true;
				}
			}
		}
		return false;
	}
}

bool EnemyPositioning::ChooseStandPoint(const FEnemyStandQuery& Query, FRandomStream& Random, FVector& OutPoint)
{
	if (Private::ShouldStay(Query))
	{
		return false;
	}
	const FVector Away = Private::BaseDirection(Query, Random);
	OutPoint = Private::PointAt(Query, Away, Private::RandomTurn(Query, Random), Private::StandRadius(Query));
	return true;
}

bool EnemyPositioning::ChooseReachableStandPoint(const FEnemyStandQuery& Query, FRandomStream& Random,
	TFunctionRef<bool(FVector&)> Accept, FVector& OutPoint)
{
	if (Private::ShouldStay(Query))
	{
		return false;
	}
	const FVector Away = Private::BaseDirection(Query, Random);
	const float Turn = Private::RandomTurn(Query, Random);
	if (Query.SectorYaw.IsSet() && Private::FindInSector(Query, Away, Turn, Accept, OutPoint))
	{
		return true;
	}
	// The preferred point first, then further and further around the target, alternating sides.
	const float Radius = Private::StandRadius(Query);
	const auto Try = [&](const float Extra)
	{
		FVector Point = Private::PointAt(Query, Away, Turn + Extra, Radius);
		const bool bAccepted = Private::AcceptAtEitherHeight(Query, Accept, Point);
		OutPoint = bAccepted ? Point : OutPoint;
		return bAccepted;
	};
	if (Try(0.f))
	{
		return true;
	}
	const int32 Steps = Query.SweepStepDegrees > 0.f ? FMath::FloorToInt32(UE_PI / FMath::DegreesToRadians(Query.SweepStepDegrees) + UE_KINDA_SMALL_NUMBER) : 0;
	for (int32 Step = 1; Step <= Steps; ++Step)
	{
		if (Try(Step * Query.SweepStepDegrees) || Try(-Step * Query.SweepStepDegrees))
		{
			return true;
		}
	}
	return false;
}

FVector EnemyPositioning::NextArcWaypoint(const FEnemyArcQuery& Query)
{
	const FVector FromTarget = Query.Self - Query.Target;
	const FVector GoalFromTarget = Query.Goal - Query.Target;
	const float SelfYaw = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
	const float GoalYaw = FMath::RadiansToDegrees(FMath::Atan2(GoalFromTarget.Y, GoalFromTarget.X));
	const float Turn = FMath::FindDeltaAngleDegrees(SelfYaw, GoalYaw);
	if (FMath::Abs(Turn) <= Query.MaxStepDegrees)
	{
		return Query.Goal;
	}
	const float Radius = FMath::Clamp(float(FromTarget.Size2D()), Query.MinDistance, FMath::Max(Query.MinDistance, Query.MaxDistance));
	const float Yaw = SelfYaw + FMath::Sign(Turn) * Query.MaxStepDegrees;
	FVector Waypoint = Query.Target + FVector(Radius, 0.f, 0.f).RotateAngleAxis(Yaw, FVector::UpVector);
	Waypoint.Z = Query.Self.Z;
	return Waypoint;
}

FVector EnemyPositioning::ChooseArcGoal(const FEnemyArcQuery& Query, TFunctionRef<bool(FVector&)> Accept)
{
	if (NextArcWaypoint(Query).Equals(Query.Goal, 1.f))
	{
		return Query.Goal;
	}
	const FVector FromTarget = Query.Self - Query.Target;
	const float SelfYaw = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
	const FVector GoalFromTarget = Query.Goal - Query.Target;
	const float GoalYaw = FMath::RadiansToDegrees(FMath::Atan2(GoalFromTarget.Y, GoalFromTarget.X));
	const float Side = FMath::Sign(FMath::FindDeltaAngleDegrees(SelfYaw, GoalYaw));
	const float Radius = FMath::Clamp(float(FromTarget.Size2D()), Query.MinDistance, FMath::Max(Query.MinDistance, Query.MaxDistance));
	const float Step = Side * Query.MaxStepDegrees;
	for (const float Turn : {Step, 0.5f * Step, -Step, -0.5f * Step, 0.f})
	{
		FVector Waypoint = Query.Target + FVector(Radius, 0.f, 0.f).RotateAngleAxis(SelfYaw + Turn, FVector::UpVector);
		Waypoint.Z = Query.Self.Z;
		if (Accept(Waypoint))
		{
			return Waypoint;
		}
	}
	return Query.Goal;
}

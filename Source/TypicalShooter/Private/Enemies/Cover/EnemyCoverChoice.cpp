#include "Enemies/Cover/EnemyCoverChoice.h"

#include "Engine/World.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "NavigationSystem.h"
#include "TypicalShooter.h"

namespace EnemyCoverChoice::Private
{
	float YawAround(const FVector& Target, const FVector& Point)
	{
		const FVector Offset = Point - Target;
		return FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X));
	}

	bool IsLineBlocked(const UWorld& World, const FVector& From, const FVector& To, const FEnemyCoverRequest& Request,
		const AActor* Requester, AActor*& OutBlocker)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyCoverLine), false, Requester);
		Params.AddIgnoredActor(Request.TargetActor);
		FHitResult Hit;
		const bool bBlocked = World.LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
		OutBlocker = bBlocked ? Hit.GetActor() : nullptr;
		return bBlocked;
	}

	/** The cover itself stops the target's line to the hidden enemy's eyes. */
	bool IsShielded(const UWorld& World, const FEnemyCoverCandidate& Candidate, const FEnemyCoverRequest& Request,
		const AActor* Requester, const FEnemyCoverScoreSettings& Settings)
	{
		const float EyeHeight = Candidate.Spot.bLow ? Settings.HiddenEyeHeightLow : Settings.HiddenEyeHeightHigh;
		AActor* Blocker = nullptr;
		return IsLineBlocked(World, Request.TargetEyes, Candidate.Spot.Location + FVector(0.f, 0.f, EyeHeight), Request, Requester, Blocker)
			&& Blocker == Candidate.Handle.Cover.Get();
	}

	/** Onto the navmesh with a path from the enemy; any point when there is no navigation data (tests). */
	bool ReachOnNavmesh(UWorld& World, FEnemyCoverSpot& Spot, const FEnemyCoverRequest& Request, const FEnemyCoverScoreSettings& Settings)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
		ANavigationData* Data = Nav ? Nav->GetDefaultNavDataInstance() : nullptr;
		if (!Data)
		{
			return true;
		}
		FNavLocation Projected;
		if (!Nav->ProjectPointToNavigation(Spot.Location, Projected, Settings.SpotNavExtent))
		{
			return false;
		}
		FNavLocation Start;
		if (!Nav->ProjectPointToNavigation(Request.Self, Start, Settings.SelfNavExtent))
		{
			return false;
		}
		const FPathFindingQuery Query(nullptr, *Data, Start.Location, Projected.Location);
		if (!Nav->TestPathSync(Query))
		{
			return false;
		}
		Spot.Location = Projected.Location;
		return true;
	}
}

int32 EnemyCoverChoice::FindVisiblePeek(const UWorld& World, const FEnemyCoverSpot& Spot, const FVector& TargetEyes,
	const AActor* Requester, const AActor* TargetActor, const FEnemyCoverScoreSettings& Settings)
{
	FEnemyCoverRequest Request;
	Request.TargetEyes = TargetEyes;
	Request.TargetActor = TargetActor;
	AActor* Blocker = nullptr;
	return Spot.PeekPoints.IndexOfByPredicate([&](const FVector& Peek)
	{
		return !Private::IsLineBlocked(World, Peek + FVector(0.f, 0.f, Settings.PeekEyeHeight), TargetEyes, Request, Requester, Blocker);
	});
}

TOptional<float> EnemyCoverChoice::Score(const FEnemyCoverSpot& Spot, const FEnemyCoverRequest& Request, const bool bPeekSeesTarget,
	const FEnemyCoverScoreSettings& Settings)
{
	if (Request.bHighOnly && Spot.bLow)
	{
		return {};
	}
	const double Distance = FVector::Dist2D(Spot.Location, Request.Target);
	if (Distance < Request.MinDistance || Distance > Request.MaxDistance)
	{
		return {};
	}
	const FVector ToTarget = (Request.Target - Spot.Location).GetSafeNormal2D();
	if (FVector::DotProduct(-Spot.Normal, ToTarget) < FMath::Cos(FMath::DegreesToRadians(Settings.ProtectAngle)))
	{
		return {};
	}
	const float OffSector = Request.SectorYaw.IsSet()
		? FMath::Abs(FMath::FindDeltaAngleDegrees(*Request.SectorYaw, Private::YawAround(Request.Target, Spot.Location))) : 0.f;
	const float Walk = FVector::Dist2D(Request.Self, Spot.Location);
	return Settings.SectorWeight * OffSector / 180.f + Settings.TravelWeight * Walk / FMath::Max(Settings.TravelDistance, 1.f)
		- (bPeekSeesTarget ? Settings.PeekSightBonus : 0.f);
}

TOptional<FEnemyCoverCandidate> EnemyCoverChoice::PickBest(const TArray<FEnemyCoverCandidate>& Candidates,
	const FEnemyCoverRequest& Request, const FEnemyCoverScoreSettings& Settings,
	TFunctionRef<bool(FEnemyCoverCandidate&, bool& bOutPeekSees)> Check)
{
	TOptional<FEnemyCoverCandidate> Best;
	float BestScore = TNumericLimits<float>::Max();
	for (const FEnemyCoverCandidate& Original : Candidates)
	{
		if (!Score(Original.Spot, Request, false, Settings).IsSet())
		{
			continue;
		}
		FEnemyCoverCandidate Candidate = Original;
		bool bPeekSees = false;
		if (!Check(Candidate, bPeekSees))
		{
			continue;
		}
		const TOptional<float> Value = Score(Candidate.Spot, Request, bPeekSees, Settings);
		if (Value.IsSet() && *Value < BestScore)
		{
			BestScore = *Value;
			Best = Candidate;
		}
	}
	return Best;
}

TOptional<FEnemyCoverCandidate> EnemyCoverChoice::FindBest(UWorld& World, const AActor* Requester, const FEnemyCoverRequest& Request,
	const FEnemyCoverScoreSettings& Settings)
{
	const UEnemyCoverSubsystem* Registry = World.GetSubsystem<UEnemyCoverSubsystem>();
	if (!Registry)
	{
		return {};
	}
	return PickBest(Registry->GetFreeSpots(Requester), Request, Settings, [&](FEnemyCoverCandidate& Candidate, bool& bOutPeekSees)
	{
		if (!Private::IsShielded(World, Candidate, Request, Requester, Settings))
		{
			UE_LOG(LogTypicalShooter, VeryVerbose, TEXT("%s: cover spot %s not shielded from %s"), *GetNameSafe(Requester),
				*Candidate.Spot.Location.ToCompactString(), *Request.TargetEyes.ToCompactString());
			return false;
		}
		if (!Private::ReachOnNavmesh(World, Candidate.Spot, Request, Settings))
		{
			UE_LOG(LogTypicalShooter, VeryVerbose, TEXT("%s: cover spot %s not reachable"), *GetNameSafe(Requester),
				*Candidate.Spot.Location.ToCompactString());
			return false;
		}
		bOutPeekSees = FindVisiblePeek(World, Candidate.Spot, Request.TargetEyes, Requester, Request.TargetActor, Settings) != INDEX_NONE;
		return true;
	});
}

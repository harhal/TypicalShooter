#include "LevelGen/KeyCardLanding.h"

#include "Algo/AllOf.h"
#include "Algo/Sort.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Floor/FloorSearch.h"
#include "NavigationData.h"
#include "NavigationSystem.h"

namespace KeyCardLandingPrivate
{
	struct FSearch
	{
		const UWorld& World;
		const FKeyCardArena& Arena;
		const FKeyCardLandingSettings& Settings;
		TConstArrayView<FVector> KeepClear;

		/** The floor at Aside from From if no wall is between them and it is the floor of its cell of the arena. */
		TOptional<FVector> FindFloor(const FVector& From, const FVector& Aside) const
		{
			FHitResult Floor;
			if (!FloorSearch::FindAside(World, From, Aside, Settings.FloorReach, Floor))
			{
				return {};
			}
			// A floor a step under the plane of its cell is still that cell's.
			const TOptional<FVector> Cell = Arena.FindCellFloor(Floor.ImpactPoint + Settings.StepHeight * FVector::UpVector);
			return Cell && FMath::Abs(Cell->Z - Floor.ImpactPoint.Z) <= Settings.StepHeight ? TOptional<FVector>(Floor.ImpactPoint) : TOptional<FVector>();
		}

		/** A player at an enemy's spawn point can walk to Place; a level without a navmesh cannot tell. */
		bool CanWalkTo(const FVector& Place) const
		{
			const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
			const ANavigationData* Data = Nav ? Nav->GetDefaultNavDataInstance() : nullptr;
			FNavLocation Start;
			if (!Data || Arena.SpawnPoints.IsEmpty() || !Nav->ProjectPointToNavigation(Arena.SpawnPoints[0], Start, FVector(Settings.Room), Data))
			{
				return true;
			}
			FNavLocation End;
			return Nav->ProjectPointToNavigation(Place, End, FVector(Settings.Room), Data)
				&& Nav->TestPathSync(FPathFindingQuery(nullptr, *Data, Start.Location, End.Location));
		}

		/** Place on the floor if the card can lie at Aside from From. */
		TOptional<FVector> TryPlace(const FVector& From, const FVector& Aside) const
		{
			const TOptional<FVector> Place = FindFloor(From, Aside);
			const FVector Over = From + Aside;
			const auto HasFloor = [this, &Over](const FVector& Side) { return FindFloor(Over, Settings.Room * Side).IsSet(); };
			const bool bFits = Place && KeyCardLanding::IsClear(Settings, *Place, KeepClear)
				&& Algo::AllOf(TArray<FVector>{FVector::ForwardVector, FVector::BackwardVector, FVector::RightVector, FVector::LeftVector}, HasFloor)
				&& CanWalkTo(*Place);
			return bFits ? Place : TOptional<FVector>();
		}

		/** Aside from From, else the nearest to it in the circles around From. */
		TOptional<FVector> FindAround(const FVector& From, const FVector& Aside) const
		{
			TArray<FVector> Ways;
			for (int32 Circle = 1; Circle <= Settings.Circles; ++Circle)
			{
				for (int32 Index = 0; Index < Settings.PlacesPerCircle; ++Index)
				{
					const double Turn = UE_DOUBLE_TWO_PI * Index / Settings.PlacesPerCircle;
					Ways.Add(Circle * Settings.CircleStep * FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0.0));
				}
			}
			Algo::SortBy(Ways, [&Aside](const FVector& Way) { return FVector::DistSquared2D(Way, Aside); });
			Ways.Insert(Aside, 0);
			for (const FVector& Way : Ways)
			{
				if (const TOptional<FVector> Place = TryPlace(From, Way))
				{
					return Place;
				}
			}
			return {};
		}
	};
}

TOptional<FVector> FKeyCardArena::FindCellFloor(const FVector& Place) const
{
	// The floor of a cell may be a bit under its plane: the cell is asked a unit higher.
	const FLevelCell Cell = Geometry.FindCell(Place + FVector::UpVector);
	return Cells.Contains(Cell) ? TOptional<FVector>(Geometry.GetCellLocation(Cell)) : TOptional<FVector>();
}

bool KeyCardLanding::IsClear(const FKeyCardLandingSettings& Settings, const FVector& Place, const TConstArrayView<FVector> KeepClear)
{
	return Algo::AllOf(KeepClear, [&](const FVector& Other) { return FVector::DistSquared2D(Other, Place) >= FMath::Square(Settings.ClearOfRemains); });
}

FVector KeyCardLanding::Find(const UWorld& World, const FKeyCardArena& Arena, const FKeyCardLandingSettings& Settings, const FVector& Body,
	const FVector& Wanted, const TConstArrayView<FVector> KeepClear)
{
	const KeyCardLandingPrivate::FSearch Search{World, Arena, Settings, KeepClear};
	const FVector Aside(FVector2D(Wanted - Body), 0.0);
	if (const TOptional<FVector> Place = Search.FindAround(Body, Aside))
	{
		return *Place;
	}
	TArray<FVector> Points = Arena.SpawnPoints;
	Algo::SortBy(Points, [&Body](const FVector& Point) { return FVector::DistSquared(Point, Body); });
	for (const FVector& Point : Points)
	{
		if (const TOptional<FVector> Place = Search.FindAround(Point + Settings.Room * FVector::UpVector, FVector::ZeroVector))
		{
			return *Place;
		}
	}
	return Points.IsEmpty() ? Body : Points[0];
}

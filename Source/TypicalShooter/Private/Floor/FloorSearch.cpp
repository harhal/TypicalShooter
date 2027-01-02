#include "Floor/FloorSearch.h"

#include "Algo/AllOf.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

namespace FloorSearchPrivate
{
	bool TraceLevel(const UWorld& World, const FVector& From, const FVector& To, FHitResult& OutHit)
	{
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(FloorSearch), false);
		return World.LineTraceSingleByObjectType(OutHit, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	}

	/** Place is over floor of Height that goes on to all sides of it. */
	bool HasRoom(const UWorld& World, const FVector& Place, const double Yaw, const double Height, const double Reach, const FloorSearch::FRoom& Room)
	{
		const FVector Ahead = FRotator(0.0, Yaw, 0.0).Vector();
		const FVector Right = FVector::UpVector ^ Ahead;
		for (const FVector& Side : {Ahead, Right, -Ahead, -Right})
		{
			FHitResult Floor;
			if (!FloorSearch::FindAside(World, Place, Room.Radius * Side, Reach, Floor) || FMath::Abs(Floor.ImpactPoint.Z - Height) > Room.Step)
			{
				return false;
			}
		}
		return true;
	}
}

bool FloorSearch::Find(const UWorld& World, const FVector& From, const double Reach, FHitResult& OutFloor)
{
	return FloorSearchPrivate::TraceLevel(World, From, From - Reach * FVector::UpVector, OutFloor) && !OutFloor.bStartPenetrating;
}

bool FloorSearch::FindAside(const UWorld& World, const FVector& From, const FVector& Aside, const double Reach, FHitResult& OutFloor)
{
	FHitResult Wall;
	return !FloorSearchPrivate::TraceLevel(World, From, From + Aside, Wall) && Find(World, From + Aside, Reach, OutFloor);
}

FVector FloorSearch::FindRoomAside(const UWorld& World, const FVector& From, const FVector& Aside, const double Reach, const FRoom& Room,
	const TConstArrayView<FVector> Beside)
{
	FHitResult Under;
	if (!Find(World, From, Reach, Under))
	{
		return FVector::ZeroVector;
	}
	for (int32 Try = Room.Tries; Try > 0; --Try)
	{
		const FVector Part = Aside * Try / Room.Tries;
		const auto IsFree = [&](const FVector& Place)
		{
			FHitResult Floor;
			return FindAside(World, From, Place, Reach, Floor)
				&& FloorSearchPrivate::HasRoom(World, From + Place, Aside.Rotation().Yaw, Under.ImpactPoint.Z, Reach, Room);
		};
		if (IsFree(Part) && Algo::AllOf(Beside, [&](const FVector& Other) { return IsFree(Part + Other); }))
		{
			return Part;
		}
	}
	return FVector::ZeroVector;
}

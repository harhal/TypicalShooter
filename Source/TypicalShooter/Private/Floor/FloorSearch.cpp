#include "Floor/FloorSearch.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"

namespace FloorSearchPrivate
{
	bool TraceLevel(const UWorld& World, const FVector& From, const FVector& To, FHitResult& OutHit)
	{
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(FloorSearch), false);
		return World.LineTraceSingleByObjectType(OutHit, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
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

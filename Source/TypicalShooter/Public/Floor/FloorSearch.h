// Where something that falls comes to lie on the level's floor: blood, scrap.

#pragma once

#include "CoreMinimal.h"

struct FHitResult;

namespace FloorSearch
{
	/** The level's floor at most Reach cm under From. */
	TYPICALSHOOTER_API bool Find(const UWorld& World, const FVector& From, double Reach, FHitResult& OutFloor);

	/** The floor under the place Aside of From, if no wall is between them. */
	TYPICALSHOOTER_API bool FindAside(const UWorld& World, const FVector& From, const FVector& Aside, double Reach, FHitResult& OutFloor);
}

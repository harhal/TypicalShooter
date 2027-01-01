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

	/** What a place needs for something wide to lie there. */
	struct FRoom
	{
		/** This far around its middle there is floor and no wall, cm. */
		double Radius = 0.0;
		/** The floor there is no higher or lower than this, cm. */
		double Step = 0.0;
		/** How finely the way to the place is searched. */
		int32 Tries = 0;
	};

	/** The part of Aside something can go from From and still find Room on the same floor: all of it, less, or nothing.
	 *  Beside: what lies with it, from where it lies; that needs Room too. */
	TYPICALSHOOTER_API FVector FindRoomAside(const UWorld& World, const FVector& From, const FVector& Aside, double Reach, const FRoom& Room, TConstArrayView<FVector> Beside = {});
}

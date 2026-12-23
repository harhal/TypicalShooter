// Zones of level objects that sense pawns (NoConstantsInCode R7): shapes placed in the object's blueprint, asked by code.

#pragma once

#include "CoreMinimal.h"

class AActor;
class UBoxComponent;
class UShapeComponent;
class USphereComponent;

namespace LevelPawnZone
{
	/** Zone overlaps pawns only: shots, sight and the navmesh do not know it. */
	void SetUp(UShapeComponent& Zone);

	/** The middle of Actor is in Zone. */
	bool Contains(const USphereComponent& Zone, const AActor& Actor);

	/** The body of Actor reaches into Zone. */
	bool Touches(const UBoxComponent& Zone, const AActor& Actor);
}

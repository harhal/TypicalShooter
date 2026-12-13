// Measuring a tile prefab: spawned at the origin of a world, its bounds and collision (LevelTiles R6), slots and points.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTileMeasure
{
	/** Spawns Prefab at World's origin (as the builder places it, unscaled), measures it and destroys it. */
	TYPICALSHOOTER_API FLevelTileMeasure Measure(UWorld& World, UClass& Prefab);
	/** Bounds of a placed actor in the frame of Placement (its prefab space when that is where it was put), its collision and its
	 * class's trigger slots and points. */
	TYPICALSHOOTER_API FLevelTileMeasure MeasureActor(const AActor& Actor, const FTransform& Placement);
}

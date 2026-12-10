// Measuring a tile prefab: spawned at the origin of a world, its bounds and collision (LevelTiles R6).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTileMeasure
{
	/** Spawns Prefab at World's origin (as the builder places it, unscaled), measures it and destroys it. */
	TYPICALSHOOTER_API FLevelTileMeasure Measure(UWorld& World, UClass& Prefab);
}

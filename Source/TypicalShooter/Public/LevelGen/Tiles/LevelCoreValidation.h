// Checks of room core tiles (LevelGenerationRules B1, B6), part of LevelTileValidation::Check.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class ALevelCoreTileActor;

namespace LevelCoreValidation
{
	/**
	 * Issues of a core: a footprint without its anchor (0, 0) or not
	 * connected (errors), with repeats (warning). With Measure: points out of the footprint's space (errors).
	 */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> Check(const ALevelCoreTileActor& Core, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry);

	/** Cores of a shop / reward room style's set without a reward point in their prefab: offers and rewards stand there (errors). */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckRewardCores(const ULevelTileSet& Set);
}

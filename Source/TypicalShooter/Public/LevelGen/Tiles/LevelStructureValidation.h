// Checks of multi-tile structure tiles (CoreEditor R5, R6), part of LevelTileValidation::Check.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelStructureValidation
{
	/**
	 * Issues of a tile with the Structure role: not a structure tile asset, no parts, a part without a prefab or off the
	 * structure's cells (errors); a part on a Free cell (warning: other tiles may take it).
	 */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> Check(const ULevelTile& Tile);
}

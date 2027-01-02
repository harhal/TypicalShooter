// Data validation of the recycling stations (ServiceRobots R6): an arena's station stands in the corridor by it, so the corridor
// style has to have a chamfer with a slot for it and a station of each kind the encounters ask for.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class ALevelTileActor;
class ULevelBiome;
struct FLevelTileSlot;

namespace LevelStationValidation
{
	void CheckBiome(const ULevelBiome& Biome, TArray<FLevelTileIssue>& Issues);

	/** A station slot is of use in a corner chamfer only. */
	void CheckSlot(const ALevelTileActor& Tile, const FLevelTileSlot& Slot, TArray<FLevelTileIssue>& Issues);
}

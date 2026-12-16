// Big arenas over two layers (LevelGenerationRules A5): the floor on one layer, a terrace over part of it on the next,
// one ramp inside the arena up to the terrace; the rest of the layer above is the arena's air.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelTwoLayerParams;

namespace LevelRooms
{
	/** The terrace cell a ramp leads onto: the next layer, past its Uphill face. */
	TYPICALSHOOTER_API FLevelCell GetRampTop(const FLevelRamp& Ramp);

	/** Raises Arena (one layer, nothing above it yet) to two layers; false (unchanged) if the layer above is not free,
	 *  the floor is smaller than Params.MinFloorCells or no terrace / ramp fits. */
	TYPICALSHOOTER_API bool RaiseArena(FLevelRoomLayout& Layout, int32 Arena, const FLevelTwoLayerParams& Params, FRandomStream& Random);
}

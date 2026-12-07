// Third generator step: height levels of the tiles (LevelGeneration R8).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"

struct FLevelGraph;
struct FLevelShapeParams;

/** Base height level of every tile (0..MaxHeight), in height steps. */
using FLevelHeights = TMap<FHhAxialCoord, int32>;

namespace LevelLayout
{
	/**
	 * Walks the graph breadth-first from Start: each tile takes its parent's level, changed by one step with
	 * Params.HeightChangeChance and clamped to 0..Params.MaxHeight. Passages joining tiles more than one step apart
	 * (only loops can) are closed, so every passage stays walkable by a ramp or a one-step ledge.
	 */
	TYPICALSHOOTER_API FLevelHeights AssignHeights(FLevelGraph& Graph, const FHhAxialCoord& Start,
		const FLevelShapeParams& Params, FRandomStream& Random);
}

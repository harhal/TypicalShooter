// Second generator step: a maze over the region with dead ends and a few loops (LevelGeneration R7).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelGraph.h"

struct FLevelPoints;
struct FLevelShapeParams;

namespace LevelLayout
{
	/**
	 * Growing-tree spanning tree of Region from Start (each step extends the newest open tile, or a random one with
	 * Params.BranchChance), then opens Params.LoopRatio of the remaining adjacent pairs.
	 */
	TYPICALSHOOTER_API FLevelGraph BuildGraph(const TArray<FHhAxialCoord>& Region, const FHhAxialCoord& Start,
		const FLevelShapeParams& Params, FRandomStream& Random);

	/** Opens the entrance and exit gates to the outside. */
	TYPICALSHOOTER_API void OpenGates(FLevelGraph& Graph, const FLevelPoints& Points);

	/** Steps along passages from Start to every reachable tile. */
	TYPICALSHOOTER_API TMap<FHhAxialCoord, int32> FindDistances(const FLevelGraph& Graph, const FHhAxialCoord& Start);

	/** Tiles reachable from Start through passages. */
	TYPICALSHOOTER_API TSet<FHhAxialCoord> FindReachable(const FLevelGraph& Graph, const FHhAxialCoord& Start);
}

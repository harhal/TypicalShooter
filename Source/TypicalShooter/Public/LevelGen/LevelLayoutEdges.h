// Fifth generator step: what stands on every face of the level (LevelGeneration R10).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelLayout.h"

namespace LevelLayout
{
	/** The face Face of Tile seen from Tile; the same face seen from the neighbour has the same kind and swapped floors. */
	TYPICALSHOOTER_API FLevelEdge ClassifyEdge(const FLevelLayout& Layout, const FHhAxialCoord& Tile, EHexFace Face);

	/** Fills Layout.Edges: every face shared by two tiles once, every outer face once. */
	TYPICALSHOOTER_API void BuildEdges(FLevelLayout& Layout);
}

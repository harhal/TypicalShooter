// Sixth generator step: the main path, enemy spawn tiles and container tiles (LevelGeneration R12).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelLayout.h"

struct FLevelShapeParams;

namespace LevelLayout
{
	/** Tiles of the shortest paths from the entrance to every exit (ties broken by face order), entrance first. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> FindMainPath(const FLevelLayout& Layout);

	/**
	 * Fills MainPath, ContainerTiles (off the main path, dead ends first) and SpawnTiles (at least
	 * Params.MinSpawnDistance steps from the entrance, not an entrance / exit / container tile). Places fewer when
	 * there are not enough candidates.
	 */
	TYPICALSHOOTER_API void PlaceMarkers(FLevelLayout& Layout, const FLevelShapeParams& Params, FRandomStream& Random);
}

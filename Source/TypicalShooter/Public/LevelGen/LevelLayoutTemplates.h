// Fourth generator step: a tile template and rotation for every tile (LevelGeneration R9).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Hex/HexFaces.h"
#include "LevelGen/LevelLayoutHeights.h"

class ULevelTileTemplate;
struct FLevelGraph;

/** The template a tile is built from and its rotation (steps of 60 degrees clockwise). */
struct FLevelTilePlacement
{
	const ULevelTileTemplate* Template = nullptr;
	int32 Rotation = 0;
};

using FLevelPlacements = TMap<FHhAxialCoord, FLevelTilePlacement>;

namespace LevelLayout
{
	/** Floor height at Face of a placed tile, in height steps: its level plus the template's face offset. */
	TYPICALSHOOTER_API int32 GetFloorHeight(const FLevelTilePlacement& Placement, int32 Level, EHexFace Face);

	/**
	 * Picks a template and rotation for every tile, in graph order. A candidate fits when its rotation is allowed,
	 * every passage of the tile (gates to the outside included) is a possible passage of the template and, at every
	 * passage between tiles, its floor is within one step of the neighbour's (the neighbour's placed face; a flat floor
	 * at its level if not placed yet). Candidates with more passages level with the neighbour win, then those whose
	 * passages match exactly; ties go by weight.
	 * Returns false (OutFailedTile = the first tile without a candidate) if the set lacks a fitting template.
	 */
	TYPICALSHOOTER_API bool MatchTemplates(const FLevelGraph& Graph, const FLevelHeights& Heights,
		const TArray<const ULevelTileTemplate*>& Templates, FRandomStream& Random,
		FLevelPlacements& OutPlacements, FHhAxialCoord& OutFailedTile);
}

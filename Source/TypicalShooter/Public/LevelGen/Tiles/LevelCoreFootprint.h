// Cells of a room core's footprint, rotated and placed on a level cell (LevelGenerationRules B1, B2). Pure.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Rooms/LevelCell.h"

struct FLevelRoomGeometry;

namespace LevelCoreFootprint
{
	/** Offset rotated about the anchor clockwise by Steps * 60 degrees, the same way as HexFaces::RotateMask. */
	TYPICALSHOOTER_API FHhAxialCoord Rotate(const FHhAxialCoord& Offset, int32 Steps);

	/** Footprint offsets (empty = the anchor alone) rotated by Steps and moved to Anchor, on Anchor's layer; no repeats. */
	TYPICALSHOOTER_API TArray<FLevelCell> GetCells(const TArray<FHhAxialCoord>& Footprint, const FLevelCell& Anchor, int32 Steps);

	/** The offset of the cell a location in the prefab's frame (origin = the anchor cell's floor centre, unrotated) is over. */
	TYPICALSHOOTER_API FHhAxialCoord FindOffset(const FVector& Local, const FLevelRoomGeometry& Geometry);
}

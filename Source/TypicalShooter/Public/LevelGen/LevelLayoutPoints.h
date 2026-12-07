// First generator step: the level's tile region, its entrance and exits (LevelGeneration R6).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Hex/HexFaces.h"

struct FLevelShapeParams;

/** Entrance and exits of a level, all on the region's border, each with its gate on a face looking outside. */
struct FLevelPoints
{
	FHhAxialCoord Entrance;
	EHexFace EntranceFace = EHexFace::Right;
	TArray<FHhAxialCoord> Exits;
	TArray<EHexFace> ExitFaces;
};

namespace LevelLayout
{
	/** Every tile of a hex of Radius around the origin, in spiral order. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> MakeRegion(int32 Radius);

	/** Tiles at exactly Radius from the origin, in spiral order. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> MakeBorder(int32 Radius);

	/** Picks an entrance and Params.ExitCount exits on the border, all at least MinExitDistance apart; false if impossible. */
	TYPICALSHOOTER_API bool PickPoints(const FLevelShapeParams& Params, FRandomStream& Random, FLevelPoints& OutPoints);
}

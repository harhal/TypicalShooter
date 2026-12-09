// Where hex cells of a level stand in the world (LevelRooms geometry builds on it).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Hex/HexFaces.h"

/** World placement of a hex grid: tile size and height step, cm. Hex faces map to yaw 60 * face index. */
struct TYPICALSHOOTER_API FLevelGeometry
{
	float TileSize = 800.f;
	float HeightStep = 200.f;

	/** Centre of Tile's floor at a height level. */
	FVector GetTileLocation(const FHhAxialCoord& Tile, int32 Level) const;

	static float GetFaceYaw(EHexFace Face);
};

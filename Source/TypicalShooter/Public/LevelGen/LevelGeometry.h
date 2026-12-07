// Where tiles and edge pieces of a layout stand in the world (LevelGeneration R13).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Hex/HexFaces.h"

struct FLevelEdge;

/** World placement of a layout: tile size and height step, cm. Hex faces map to yaw 60 * face index. */
struct TYPICALSHOOTER_API FLevelGeometry
{
	float TileSize = 800.f;
	float HeightStep = 200.f;

	/** Centre of Tile's floor at a height level. */
	FVector GetTileLocation(const FHhAxialCoord& Tile, int32 Level) const;

	/** Tile prefab transform: centre at its level, yaw = Rotation * 60 degrees. */
	FTransform GetTileTransform(const FHhAxialCoord& Tile, int32 Level, int32 Rotation) const;

	/** Edge piece transform: middle of the face on the lower floor, +X away from the higher side (else out of Edge.Tile). */
	FTransform GetEdgeTransform(const FLevelEdge& Edge) const;

	static float GetFaceYaw(EHexFace Face);
};

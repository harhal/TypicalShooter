// The piece a tile preview shows a role on: one cell at the origin, the way the builder lists it (LevelTiles R7).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"

namespace LevelTilePreviewPiece
{
	/** A piece of the role in cell (0, 0) on layer 0: faces towards Right, chamfers (niches) of a straight corridor. */
	TYPICALSHOOTER_API FLevelRoomPiece Make(ELevelTileRole Role, ELevelRoomKind RoomKind, int32 Layers);
	/** Where the builder puts the role's prefab for Piece (a niche in the middle of its chamfer). */
	TYPICALSHOOTER_API FTransform GetTransform(const FLevelRoomGeometry& Geometry, ELevelTileRole Role, const FLevelRoomPiece& Piece);
	/** Lines on the cell's floor: the cell's hex, its neighbours' hexes, the piece's face or chamfer with posts a layer high. */
	TYPICALSHOOTER_API void AddCellLines(const FLevelRoomGeometry& Geometry, ELevelTileRole Role, const FLevelRoomPiece& Piece,
		TArray<TPair<FVector, FVector>>& OutCell, TArray<TPair<FVector, FVector>>& OutNeighbors, TArray<TPair<FVector, FVector>>& OutFace);
}

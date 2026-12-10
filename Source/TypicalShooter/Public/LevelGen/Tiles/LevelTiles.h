// Which level tiles fit a piece (LevelTiles R1, R2).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"

/** What a piece asks of a tile. */
struct TYPICALSHOOTER_API FLevelTileQuery
{
	ELevelTileRole Role = ELevelTileRole::Floor;
	ELevelRoomKind RoomKind = ELevelRoomKind::Normal;
	/** Height in layers (chamfers: 1 or 2; other pieces: 1). */
	int32 Layers = 1;
};

namespace LevelTiles
{
	TYPICALSHOOTER_API ELevelTileRole GetRole(const FLevelRoomPiece& Piece);

	TYPICALSHOOTER_API FLevelTileQuery MakeQuery(const FLevelRoomPiece& Piece);

	/** Tile has the query's role and its filters let the query's room kind and height through. */
	TYPICALSHOOTER_API bool Matches(const ULevelTile& Tile, const FLevelTileQuery& Query);
}

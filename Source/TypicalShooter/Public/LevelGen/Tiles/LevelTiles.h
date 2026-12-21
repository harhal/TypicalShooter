// Which level tiles fit a piece (LevelTiles R1, R2).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"

class ULevelTileSet;

/** What a piece asks of a tile. */
struct TYPICALSHOOTER_API FLevelTileQuery
{
	ELevelTileRole Role = ELevelTileRole::Floor;
	ELevelRoomKind RoomKind = ELevelRoomKind::Corridor;
	/** Height in layers (chamfers: 1 or 2; other pieces: 1). */
	int32 Layers = 1;
	/** States its place needs the prefab to support (TileStateNeeds, TileStates R13); 0 = none. */
	int32 States = 0;
};

namespace LevelTiles
{
	TYPICALSHOOTER_API ELevelTileRole GetRole(const FLevelRoomPiece& Piece);

	/** The native class a prefab of Role must be: the actor the builder drives (a door, a cab...), else the static pieces' base. */
	TYPICALSHOOTER_API UClass* GetPrefabClass(ELevelTileRole Role);

	/** What the piece's place asks of its role's tile: a railing over an overlook, a grated floor (BiomeSettings T2b). */
	TYPICALSHOOTER_API ELevelTileVariant GetVariant(const FLevelRoomPiece& Piece);

	TYPICALSHOOTER_API FLevelTileQuery MakeQuery(const FLevelRoomPiece& Piece);

	/** Tile has the query's role and its filters let the query's room kind and height through. */
	TYPICALSHOOTER_API bool Matches(const ULevelTile& Tile, const FLevelTileQuery& Query);

	/** Seed of a piece's pick: the same level picks the same tiles on every machine. */
	TYPICALSHOOTER_API int32 MakePieceSeed(int32 LevelSeed, int32 PieceIndex);

	/**
	 * A tile of Set for Query, or null if none fits (no tile of the role supports the states it needs): among the matching tiles with a weight, only those with the most
	 * filters (room kinds, height) count; one of them by weight, from Seed (same seed, same tile).
	 */
	TYPICALSHOOTER_API const ULevelTile* Pick(const ULevelTileSet& Set, const FLevelTileQuery& Query, int32 Seed);
}

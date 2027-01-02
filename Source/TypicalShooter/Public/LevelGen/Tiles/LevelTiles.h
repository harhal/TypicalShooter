// Which level tiles fit a piece (LevelTiles R1, R2).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileActor.h"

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
	/** Chamfers: one with a slot for a recycling station; without it only those with none. */
	bool bStation = false;
};

namespace LevelTiles
{
	TYPICALSHOOTER_API ELevelTileRole GetRole(const FLevelRoomPiece& Piece);

	/** The native class a prefab of Role must be: the actor the builder drives (a door, a cab...), else the static pieces' base. */
	TYPICALSHOOTER_API UClass* GetPrefabClass(ELevelTileRole Role);

	/** What the piece's place asks of its role's tile: a railing over an overlook, a grated floor (BiomeSettings T2b). */
	TYPICALSHOOTER_API ELevelTileVariant GetVariant(const FLevelRoomPiece& Piece);

	TYPICALSHOOTER_API FLevelTileQuery MakeQuery(const FLevelRoomPiece& Piece);

	/** The tile has a slot for a recycling station: picked only where one stands. Loads the class. */
	TYPICALSHOOTER_API bool HoldsStation(const TSoftClassPtr<ALevelTileActor>& TileClass);

	/** Seed of a piece's pick: the same level picks the same tiles on every machine. */
	TYPICALSHOOTER_API int32 MakePieceSeed(int32 LevelSeed, int32 PieceIndex);

	/**
	 * A tile of Set's group of the query's role, or null if none fits (none supports the states it needs): one of the usable
	 * entries by weight, from Seed (same seed, same tile).
	 */
	TYPICALSHOOTER_API TSoftClassPtr<ALevelTileActor> Pick(const ULevelTileSet& Set, const FLevelTileQuery& Query, int32 Seed);
}

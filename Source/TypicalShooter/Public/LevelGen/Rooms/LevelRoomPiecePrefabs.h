// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

struct FLevelRoomsBiome;
struct FLevelTileQuery;
class ULevelTile;
class ULevelTileSet;

namespace LevelRoomPiecePrefabs
{
	/** The biome field for the piece's kind (a kind's floor, a door stripe); railings / grates default to the grey classes. */
	TYPICALSHOOTER_API TSoftClassPtr<AActor> GetBiomePrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Piece);

	/** A tile for Query from Override (an arena style's set), else from the biome's set; null if neither has one (PuzzleSlots R5). */
	TYPICALSHOOTER_API const ULevelTile* PickTile(const FLevelRoomsBiome& Set, const ULevelTileSet* Override, const FLevelTileQuery& Query, int32 Seed);

	/** A tile of Override or the biome's tile set for the piece (picked from Seed), else GetBiomePrefab. */
	TYPICALSHOOTER_API TSoftClassPtr<AActor> GetPrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Piece, int32 Seed,
		const ULevelTileSet* Override = nullptr);

	/** Niche prefabs to roll a decor slot's index from: the biome's list, at least 1 if the tile set has niches. */
	TYPICALSHOOTER_API int32 CountNichePrefabs(const FLevelRoomsBiome& Set);

	/** The niche in Chamfer's slot: a niche tile of the set (picked from Seed), else the biome's list at PrefabIndex. */
	TYPICALSHOOTER_API TSoftClassPtr<AActor> GetNichePrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Chamfer, int32 PrefabIndex, int32 Seed);
}

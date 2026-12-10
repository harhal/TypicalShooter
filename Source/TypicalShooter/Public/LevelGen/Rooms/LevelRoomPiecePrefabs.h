// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

struct FLevelRoomsBiome;

namespace LevelRoomPiecePrefabs
{
	/** The biome field for the piece's kind (a kind's floor, a door stripe); railings / grates default to the grey classes. */
	TYPICALSHOOTER_API TSoftClassPtr<AActor> GetBiomePrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Piece);
}

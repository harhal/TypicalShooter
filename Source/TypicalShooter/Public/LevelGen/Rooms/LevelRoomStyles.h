// Room styles (LevelGenerationRules A9): every room but corridors / elevators gets a style of its kind from the biome,
// picked by the level seed (the same on every machine). Arenas pick from their own stream, as before.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"

class ULevelArenaStyle;

namespace LevelRoomStyles
{
	/** The biome's styles for a kind of room; nullptr for corridors / elevators (the biome's look). */
	TYPICALSHOOTER_API const TArray<FLevelArenaStyleEntry>* GetEntries(const FLevelRoomsBiome& Biome, ELevelRoomKind Kind);

	/** A style per block (nullptr = none: no list for its kind, or an empty one). */
	TYPICALSHOOTER_API TArray<const ULevelArenaStyle*> Pick(const FLevelRoomsBiome& Biome, const FLevelRoomLayout& Layout);
}

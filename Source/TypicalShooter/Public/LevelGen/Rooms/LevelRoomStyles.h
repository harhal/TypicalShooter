// Room styles (LevelGenerationRules A9): every room but corridors / elevators gets a style of its kind from the biome,
// picked by the level seed (the same on every machine). Arenas pick from their own stream, as before.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"

class ULevelArenaStyle;
class ULevelCoreTile;
class ULevelTileSet;

namespace LevelRoomStyles
{
	/** The biome's styles for a kind of room; nullptr for corridors / elevators (the biome's look). */
	TYPICALSHOOTER_API const TArray<FLevelArenaStyleEntry>* GetEntries(const FLevelRoomsBiome& Biome, ELevelRoomKind Kind);

	/** The biome's override of Style; nullptr if none. */
	TYPICALSHOOTER_API const FLevelRoomStyleOverride* FindOverride(const FLevelRoomsBiome& Biome, const ULevelArenaStyle* Style);

	/** Look of a room with Style (none = BiomeTheme): biome theme -> style theme -> the biome's override (A10). */
	TYPICALSHOOTER_API FLevelVisualTheme GetTheme(const FLevelVisualTheme& BiomeTheme, const FLevelRoomsBiome& Biome, const ULevelArenaStyle* Style);

	/** The style's own theme with the biome's override laid over it (what a room's light takes its tint from). */
	TYPICALSHOOTER_API FLevelVisualTheme GetStyleTheme(const FLevelRoomsBiome& Biome, const ULevelArenaStyle& Style);

	/** Tiles of a room with Style: the override's, else the style's; nullptr = the biome's. */
	TYPICALSHOOTER_API const ULevelTileSet* GetTileSet(const FLevelRoomsBiome& Biome, const ULevelArenaStyle* Style);

	/** A style per block (nullptr = none: no list for its kind, or an empty one). */
	TYPICALSHOOTER_API TArray<const ULevelArenaStyle*> Pick(const FLevelRoomsBiome& Biome, const FLevelRoomLayout& Layout);

	/**
	 * As Pick, but a block whose core (BlockCores[Block], nullptr = none; may be shorter than the blocks) has styles takes
	 * one of them by weight (LevelGenerationRules B3), from its own stream: the other blocks' picks stay as without cores.
	 */
	TYPICALSHOOTER_API TArray<const ULevelArenaStyle*> Pick(const FLevelRoomsBiome& Biome, const FLevelRoomLayout& Layout,
		const TArray<const ULevelCoreTile*>& BlockCores);
}

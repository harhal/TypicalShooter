// Room styles (LevelGenerationRules A9, BiomeSettings R5): every block gets a style of its kind from the biome — arenas
// from the weighted lists, picked by the level seed (the same on every machine), the other kinds their fixed style.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelArenaOptions.h"
#include "LevelGen/Rooms/LevelBiomeRooms.h"
#include "LevelGen/Tiles/LevelTileRole.h"

class ULevelRoomStyle;
struct FLevelRoomsParams;
class ULevelTheme;
class ULevelTileSet;
class UMaterialInterface;

namespace LevelRoomStyles
{
	/** The biome's arena list for an arena kind; nullptr for the other kinds. */
	TYPICALSHOOTER_API const TArray<FLevelArenaStyleEntry>* GetArenaEntries(const FLevelBiomeRooms& Rooms, ELevelRoomKind Kind);

	/** The fixed style of a kind that is not an arena (normal rooms take the corridors' for now); nullptr for arenas. */
	TYPICALSHOOTER_API const ULevelRoomStyle* GetFixedStyle(const FLevelBiomeRooms& Rooms, ELevelRoomKind Kind);

	/** Tiles of a room with Style; nullptr without a style or a set. */
	TYPICALSHOOTER_API const ULevelTileSet* GetTileSet(const ULevelRoomStyle* Style);

	/**
	 * The material of a role's pieces: the style's override, else the theme's master material for the structural roles
	 * (decor, pillars, cores and point tiles keep their own); null = the tile keeps its own.
	 */
	TYPICALSHOOTER_API TSoftObjectPtr<UMaterialInterface> GetMaterial(const ULevelTheme* Theme, const ULevelRoomStyle* Style, ELevelTileRole Role);

	/** A style per block (nullptr = none: an arena with an empty list, a kind without its style). */
	TYPICALSHOOTER_API TArray<const ULevelRoomStyle*> Pick(const FLevelBiomeRooms& Rooms, const FLevelRoomLayout& Layout);

	/** The plan's options of a style list (FLevelRoomsParams::BigArenaStyles): the style's height and the entry's weight,
	 *  weight 0 for an entry without a style (BiomeSettings R10a). */
	TYPICALSHOOTER_API TArray<FLevelArenaStyleOption> GetArenaOptions(const TArray<FLevelArenaStyleEntry>& Entries);

	/** The cores of the style's tile set (loads their classes). */
	TYPICALSHOOTER_API TArray<FLevelArenaCoreOption> GetCores(const ULevelRoomStyle& Style);

	/** What the biome's styles say about the plan (big arenas' heights, the boss arena's cores and height, straight corridors:
	 *  BiomeSettings R10a, R14, BossArena R6), written into Params; a missing style changes nothing. */
	TYPICALSHOOTER_API void FillPlanParams(const FLevelBiomeRooms& Rooms, FLevelRoomsParams& Params);

	/** Params with FillPlanParams applied: a client's, whose copy came without the cores. */
	TYPICALSHOOTER_API FLevelRoomsParams GetPlanParams(const FLevelBiomeRooms& Rooms, const FLevelRoomsParams& Params);

	/** Tile sets of all the biome's styles, each once (cores are placed from them). */
	TYPICALSHOOTER_API TArray<const ULevelTileSet*> GetAllTileSets(const FLevelBiomeRooms& Rooms);
}

// Which rooms get a core, which one and where (LevelGenerationRules B1, B2). Pure: the same layout and seed place the same
// cores on every machine.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelGen/Tiles/LevelTileRole.h"

class ALevelCoreTileActor;
class ULevelTileSet;
struct FLevelCoreChances;

/** A core a room may take and its weight among the room's candidates (the tile set entry's weight). */
struct TYPICALSHOOTER_API FLevelCoreCandidate
{
	/** Index into the cores Place is given. */
	int32 Core = INDEX_NONE;
	float Weight = 0.f;
	/** Its entry in the tile set's role. */
	int32 Entry = INDEX_NONE;
};

/** A core placed in a room. */
struct TYPICALSHOOTER_API FLevelCorePlacement
{
	int32 Block = INDEX_NONE;
	/** Index into the cores Place was given. */
	int32 Core = INDEX_NONE;
	FLevelCell Anchor;
	/** Clockwise 60 degree steps of the footprint (and the prefab). */
	int32 Rotation = 0;
	/** The footprint's cells in the room. */
	TArray<FLevelCell> Cells;
	/** The role of each of Cells (CoreEditor R1); empty = all Solid. */
	TArray<ELevelTileCellRole> Roles;

	/** The cells the core takes from other tiles: all but the Free ones (CoreEditor R2). */
	TArray<FLevelCell> GetTakenCells() const;

	/** The cells of these roles. */
	TArray<FLevelCell> GetCellsOf(TFunctionRef<bool(ELevelTileCellRole)> Filter) const;

	/** Solid and Cover cells: nobody walks through them. */
	TArray<FLevelCell> GetBlockingCells() const;
};

namespace LevelRoomCores
{
	/** One of Candidates by weight, removed from them; INDEX_NONE if none has a weight. */
	TYPICALSHOOTER_API int32 TakeByWeight(TArray<FLevelCoreCandidate>& Candidates, FRandomStream& Random);

	/** Corridors and elevator shafts never hold a core (LevelGenerationRules B2). */
	TYPICALSHOOTER_API bool CanHoldCore(ELevelRoomKind Kind);

	/** The tiles a room of Kind takes as its core: Shop in shops (TileActor R13), Core elsewhere. */
	TYPICALSHOOTER_API ELevelTileRole GetTileRole(ELevelRoomKind Kind);

	/** Every anchor and rotation where Core's footprint lies on cells of Block: no ramp or stair cells, no door cells unless
	 *  the core allows them. */
	TYPICALSHOOTER_API TArray<FLevelCorePlacement> FindFits(const FLevelRoomLayout& Layout, int32 Block, const ALevelCoreTileActor& Core);

	/**
	 * The entries of each block's tile set of its kind's role (GetTileRole) (BiomeSettings: the room style's set holds its cores) as candidates;
	 * the distinct cores are appended to Cores. Blocks without a set, corridors and shafts get none.
	 */
	TYPICALSHOOTER_API TArray<TArray<FLevelCoreCandidate>> GatherCandidates(const FLevelRoomLayout& Layout,
		const TArray<const ULevelTileSet*>& BlockSets, TArray<const ALevelCoreTileActor*>& Cores);

	/**
	 * At most one core per room. A block that has a core's shape gets that core where the plan put it (ArenaCores R1); else with its kind's chance, one of the block's candidates by weight; a core
	 * that fits nowhere is dropped and another picked (a core leaves free cells for the reward tiles of the rewards its loaded
	 * prefab has no reward point for, and in a fight block without spawn points of its own a spawn cell,
	 * LevelRoomPointTiles::IsSpawnCell; TileOccupancy R4; a shop's tile stands with its back, +X, at a wall away from the doors); its place at random among the fits. Each block has its own random
	 * stream from Seed, so one room's pick does not shift another's.
	 */
	TYPICALSHOOTER_API TArray<FLevelCorePlacement> Place(const FLevelRoomLayout& Layout, const TArray<const ALevelCoreTileActor*>& Cores,
		const TArray<TArray<FLevelCoreCandidate>>& Candidates, const FLevelCoreChances& Chances, int32 Seed);

	/** How many cells of Role the cores of Block have (CoreEditor R2: SpawnPoint cells spare spawn tiles). */
	TYPICALSHOOTER_API int32 CountCells(const TArray<FLevelCorePlacement>& Placements, int32 Block, ELevelTileCellRole Role);

	/** The core of each of BlockCount blocks (nullptr = none). */
	TYPICALSHOOTER_API TArray<const ALevelCoreTileActor*> GetBlockCores(const TArray<FLevelCorePlacement>& Placements,
		const TArray<const ALevelCoreTileActor*>& Cores, int32 BlockCount);
}

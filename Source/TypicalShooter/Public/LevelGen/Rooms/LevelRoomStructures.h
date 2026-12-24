// Which arenas and corridors get multi-tile structures and where (CoreEditor R5). Pure: the same layout and seed place
// the same structures on every machine. Runs after the cores, before point tiles and cover.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileCell.h"

class ALevelStructureTileActor;
class ULevelTileSet;
struct FLevelStructureChances;

/** A structure placed in a block. */
struct TYPICALSHOOTER_API FLevelStructurePlacement
{
	int32 Block = INDEX_NONE;
	/** Index into the structures Place was given. */
	int32 Structure = INDEX_NONE;
	FLevelCell Anchor;
	/** Clockwise 60 degree steps of the template and its parts. */
	int32 Rotation = 0;
	TArray<FLevelPlacedTileCell> Cells;

	/** All but the Free cells: no other tile stands there. */
	TArray<FLevelCell> GetTakenCells() const;
	/** Solid and Cover cells: nobody walks through them. */
	TArray<FLevelCell> GetBlockingCells() const;
};

/** What is taken before the structures, and how much each block must keep free. */
struct TYPICALSHOOTER_API FLevelStructureSpace
{
	/** Cells other tiles took (the cores' non-Free cells). */
	TSet<FLevelCell> Taken;
	/** Cells nobody walks through (the cores' Solid / Cover cells). */
	TSet<FLevelCell> Blocked;
	/** Per block: floor cells that must stay free for the tiles placed later (reward and spawn tiles). */
	TArray<int32> KeepFree;
};

namespace LevelRoomStructures
{
	/** Arenas and corridors hold structures. */
	TYPICALSHOOTER_API bool CanHoldStructure(ELevelRoomKind Kind);

	/** The Structure role entries of each block's tile set as candidates; the distinct structures are appended to Structures. */
	TYPICALSHOOTER_API TArray<TArray<FLevelCoreCandidate>> GatherCandidates(const FLevelRoomLayout& Layout,
		const TArray<const ULevelTileSet*>& BlockSets, TArray<const ALevelStructureTileActor*>& Structures);

	/**
	 * Every anchor and rotation where Structure fits Block: its taken cells on the block's free floor (no ramp, stair or door
	 * cell, nothing in Space.Taken), its Free cells in the block off ramps and stairs; the block stays walkable
	 * (LevelRooms::IsArenaWalkable with Space.Blocked) and keeps Space.KeepFree free cells.
	 */
	TYPICALSHOOTER_API TArray<FLevelStructurePlacement> FindFits(const FLevelRoomLayout& Layout, int32 Block, const ALevelStructureTileActor& Structure,
		const FLevelStructureSpace& Space);

	/**
	 * Up to the kind's maximum per block, each try with its chance: a candidate by weight (one that fits nowhere is dropped
	 * and another picked), its place at random among the fits. Each block has its own random stream from Seed.
	 */
	TYPICALSHOOTER_API TArray<FLevelStructurePlacement> Place(const FLevelRoomLayout& Layout, const TArray<const ALevelStructureTileActor*>& Structures,
		const TArray<TArray<FLevelCoreCandidate>>& Candidates, FLevelStructureSpace Space, const FLevelStructureChances& Chances, int32 Seed);
}

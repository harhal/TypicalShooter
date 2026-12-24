// ALevelRoomsBuilder: multi-tile structures (CoreEditor R5) — the Structure entries of each room style's tile set, placed
// by the level seed on every machine after the cores, their parts spawned with the pieces; their cells are taken.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"

namespace LevelRoomsBuilderStructures
{
	/** Rewards of Block whose tile comes later (an elevator's has none). */
	int32 CountRewards(const FLevelRoomLayout& Layout, const int32 Block)
	{
		return Layout.Rewards.FilterByPredicate([&Layout, Block](const FLevelRewardSpot& Spot)
		{
			return Spot.Kind != ELevelRewardKind::Elevator && Layout.GetBlockAt(Spot.Cell) == Block;
		}).Num();
	}
}

void ALevelRoomsBuilder::PlaceStructures()
{
	TArray<const ALevelStructureTileActor*> Found;
	const TArray<TArray<FLevelCoreCandidate>> Candidates = LevelRoomStructures::GatherCandidates(Layout, GetBlockTileSets(), Found);
	Structures = TArray<TObjectPtr<const ALevelStructureTileActor>>(Found);
	FLevelStructureSpace Space;
	Space.Taken = Occupancy.GetCells();
	Space.Blocked = Occupancy.GetBlocked();
	// The reward and spawn point tiles come after them (TileOccupancy R2): their cells stay free.
	const TMap<int32, int32> SpawnTiles = GetSpawnTileCounts();
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		Space.KeepFree.Add(LevelRoomsBuilderStructures::CountRewards(Layout, Block) + SpawnTiles.FindRef(Block));
	}
	const int32 StructureSeed = LevelSeeds::Salt(Layout.Seed, ELevelSeedStream::LevelRoomStructures);
	StructurePlacements = LevelRoomStructures::Place(Layout, Found, Candidates, MoveTemp(Space), Rooms.Structures, StructureSeed);
	for (const FLevelStructurePlacement& Placement : StructurePlacements)
	{
		Occupancy.Claim(Placement.GetTakenCells(), ELevelTileRole::Structure);
		Occupancy.MarkBlocked(Placement.GetBlockingCells(), false);
		TArray<FLevelCell> Cover;
		for (const FLevelPlacedTileCell& Cell : Placement.Cells)
		{
			if (Cell.Role == ELevelTileCellRole::Cover)
			{
				Cover.Add(Cell.Cell);
			}
		}
		Occupancy.MarkBlocked(Cover, true);
	}
}

void ALevelRoomsBuilder::SpawnStructures()
{
	for (const FLevelStructurePlacement& Placement : StructurePlacements)
	{
		const ALevelStructureTileActor* Structure = Structures[Placement.Structure];
		for (const FLevelStructurePartPlacement& Part : Structure->PlaceParts(Placement.Anchor, Placement.Rotation))
		{
			if (AActor* Actor = SpawnPiece(Part.Prefab, ALevelStructureTileActor::GetPartTransform(Part, Geometry)))
			{
				FLevelPieceSpawner::ApplyColors(*Actor, GetThemeColors());
				FLevelPieceSpawner::ApplyLamps(*Actor, Biome ? Biome->Theme.Get() : nullptr);
			}
		}
	}
}

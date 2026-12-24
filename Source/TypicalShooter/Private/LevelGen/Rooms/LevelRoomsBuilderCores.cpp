// ALevelRoomsBuilder: room cores (LevelGenerationRules B2, B5) — the Core (a shop's Shop) entries of each room style's tile set, placed by
// the level seed on every machine after the styles are picked, spawned with the pieces; their cells are taken (TileOccupancy).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Tiles/LevelTileSet.h"

bool ALevelRoomsBuilder::IsCoreCell(const FLevelCell& Cell) const
{
	return CorePlacements.ContainsByPredicate([&Cell](const FLevelCorePlacement& Placement) { return Placement.GetTakenCells().Contains(Cell); });
}

TArray<const ULevelTileSet*> ALevelRoomsBuilder::GetBlockTileSets() const
{
	TArray<const ULevelTileSet*> BlockSets;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		BlockSets.Add(LevelRoomStyles::GetTileSet(GetRoomStyle(Block)));
	}
	return BlockSets;
}

void ALevelRoomsBuilder::PlaceCores()
{
	TArray<const ALevelCoreTileActor*> Found;
	const TArray<TArray<FLevelCoreCandidate>> Candidates = LevelRoomCores::GatherCandidates(Layout, GetBlockTileSets(), Found);
	Cores = TArray<TObjectPtr<const ALevelCoreTileActor>>(Found);
	const int32 CoreSeed = LevelSeeds::Salt(Layout.Seed, ELevelSeedStream::LevelRoomCores);
	CorePlacements = LevelRoomCores::Place(Layout, Found, Candidates, Rooms.Cores, CoreSeed);
	for (const FLevelCorePlacement& Placement : CorePlacements)
	{
		Occupancy.Claim(Placement.GetTakenCells(), LevelRoomCores::GetTileRole(Layout.Blocks[Placement.Block].Kind));
		Occupancy.MarkBlocked(Placement.GetBlockingCells(), false);
		Occupancy.MarkBlocked(Placement.GetCellsOf([](const ELevelTileCellRole CellRole) { return CellRole == ELevelTileCellRole::Cover; }), true);
	}
}

FTransform ALevelRoomsBuilder::GetCoreTransform(const FLevelCorePlacement& Placement) const
{
	const FRotator Yaw(0.f, FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(Placement.Rotation)), 0.f);
	return FTransform(Yaw, Geometry.GetCellLocation(Placement.Anchor));
}

void ALevelRoomsBuilder::SpawnCores()
{
	for (const FLevelCorePlacement& Placement : CorePlacements)
	{
		const ALevelCoreTileActor* Core = Cores[Placement.Core];
		if (AActor* Actor = SpawnPiece(Core->GetClass(), GetCoreTransform(Placement)))
		{
			AddSpawnPoints(Placement.Block, *Actor);
			TInlineComponentArray<ULevelRewardPointComponent*> Points(Actor);
			for (ULevelRewardPointComponent* Point : Points)
			{
				CoreRewardPoints.FindOrAdd(Placement.Block).Add(Point);
			}
			FLevelPieceSpawner::ApplyColors(*Actor, GetThemeColors());
			FLevelPieceSpawner::ApplyLamps(*Actor, Biome ? Biome->Theme.Get() : nullptr);
		}
	}
}

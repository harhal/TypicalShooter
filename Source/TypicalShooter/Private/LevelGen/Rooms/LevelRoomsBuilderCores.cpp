// ALevelRoomsBuilder: room cores (LevelGenerationRules B2, B5) — the Core entries of each room style's tile set, placed by
// the level seed on every machine after the styles are picked, spawned with the pieces; cover keeps off their cells.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileSet.h"

bool ALevelRoomsBuilder::IsCoreCell(const FLevelCell& Cell) const
{
	return CorePlacements.ContainsByPredicate([&Cell](const FLevelCorePlacement& Placement) { return Placement.Cells.Contains(Cell); });
}

void ALevelRoomsBuilder::PlaceCores()
{
	TArray<const ULevelTileSet*> BlockSets;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		BlockSets.Add(LevelRoomStyles::GetTileSet(GetRoomStyle(Block)));
	}
	TArray<const ULevelCoreTile*> Found;
	const TArray<TArray<FLevelCoreCandidate>> Candidates = LevelRoomCores::GatherCandidates(Layout, BlockSets, Found);
	Cores = TArray<TObjectPtr<const ULevelCoreTile>>(Found);
	const int32 CoreSeed = LevelSeeds::Salt(Layout.Seed, TEXT("LevelRoomCores"));
	CorePlacements = LevelRoomCores::Place(Layout, Found, Candidates, Rooms.Cores, CoreSeed);
	Layout.Covers.RemoveAll([this](const FLevelCoverSpot& Spot)
	{
		return LevelRooms::GetCoverCells(Spot).ContainsByPredicate([this](const FLevelCell& Cell) { return IsCoreCell(Cell); });
	});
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
		const ULevelCoreTile* Core = Cores[Placement.Core];
		if (AActor* Actor = SpawnPiece(Core->Prefab, GetCoreTransform(Placement)))
		{
			AddSpawnPoints(Placement.Block, *Actor);
			for (const FTransform& Point : LevelTilePoints::Collect(Actor->GetClass()).Rewards)
			{
				CoreRewardPoints.FindOrAdd(Placement.Block).Add((Point * Actor->GetActorTransform()).GetLocation());
			}
			FLevelPieceSpawner::ApplyColors(*Actor, GetThemeColors());
			FLevelPieceSpawner::ApplyLamps(*Actor, Biome ? Biome->Theme.Get() : nullptr);
		}
	}
}

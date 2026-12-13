// ALevelRoomsBuilder: room cores (LevelGenerationRules B2, B5) — placed by the level seed on every machine before the
// rooms' styles (a core picks its room's style), spawned with the pieces; cover keeps off their cells.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileSet.h"

bool ALevelRoomsBuilder::IsCoreCell(const FLevelCell& Cell) const
{
	return CorePlacements.ContainsByPredicate([&Cell](const FLevelCorePlacement& Placement) { return Placement.Cells.Contains(Cell); });
}

void ALevelRoomsBuilder::PlaceCores()
{
	Cores.Reset();
	const ULevelTileSet* TileSet = Biome->Rooms.TileSet;
	for (const ULevelTile* Tile : TileSet ? TileSet->Tiles : TArray<TObjectPtr<const ULevelTile>>())
	{
		if (const ULevelCoreTile* Core = Cast<ULevelCoreTile>(Tile))
		{
			Cores.Add(Core);
		}
	}
	const int32 CoreSeed = LevelSeeds::Salt(Layout.Seed, TEXT("LevelRoomCores"));
	CorePlacements = LevelRoomCores::Place(Layout, TArray<const ULevelCoreTile*>(Cores), Rooms.Cores, CoreSeed);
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
			const ULevelArenaStyle* Style = GetRoomStyle(Placement.Block);
			FLevelPieceSpawner::ApplyColors(*Actor, GetRoomTheme(Style));
		}
	}
}

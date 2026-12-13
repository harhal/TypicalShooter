// ALevelRoomsBuilder: point tiles apart from the cores (LevelGenerationRules B4a, B6) — spawn tiles on the fight blocks'
// cells, picked by the level seed on every machine; the server's arenas take their spawn points.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"

void ALevelRoomsBuilder::AddSpawnPoints(const int32 Block, const AActor& Piece)
{
	for (const FTransform& Point : LevelTilePoints::Collect(Piece.GetClass()).Spawns)
	{
		SpawnPoints.FindOrAdd(Block).Add(Point * Piece.GetActorTransform());
	}
}

void ALevelRoomsBuilder::SpawnPointTiles()
{
	TSet<FLevelCell> Taken;
	for (const FLevelCorePlacement& Placement : CorePlacements)
	{
		Taken.Append(Placement.Cells);
	}
	const int32 TileSeed = HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomPointTiles"))));
	SpawnTileCells = LevelRoomPointTiles::PickSpawnCells(Layout, Taken, Rooms.PointTiles, TileSeed);
	for (int32 Index = 0; Index < SpawnTileCells.Num(); ++Index)
	{
		const FLevelCell& Cell = SpawnTileCells[Index];
		const int32 Block = Layout.GetBlockAt(Cell);
		const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
		const ULevelTileSet* Set = LevelRoomStyles::GetTileSet(Biome->Rooms, Style);
		const FLevelTileQuery Query{ELevelTileRole::SpawnPoint, Layout.Blocks[Block].Kind, 1};
		const ULevelTile* Tile = Set ? LevelTiles::Pick(*Set, Query, HashCombine(TileSeed, Index)) : nullptr;
		// No spawn tile in the set: the grey hatch, so enemies still have somewhere to appear.
		const TSoftClassPtr<AActor> Prefab = Tile ? Tile->Prefab : TSoftClassPtr<AActor>(ALevelGreySpawnHatch::StaticClass());
		if (AActor* Actor = SpawnPiece(Prefab, FTransform(Geometry.GetCellLocation(Cell))))
		{
			FLevelPieceSpawner::ApplyColors(*Actor, GetRoomTheme(Style));
			AddSpawnPoints(Block, *Actor);
		}
	}
}

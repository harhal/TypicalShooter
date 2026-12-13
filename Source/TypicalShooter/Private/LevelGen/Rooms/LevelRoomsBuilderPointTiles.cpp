// ALevelRoomsBuilder: point tiles apart from the cores (LevelGenerationRules B4a, B6) — spawn tiles on the fight blocks'
// cells, picked by the level seed on every machine; the server's arenas take their spawn points.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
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

AActor* ALevelRoomsBuilder::SpawnPointTile(const ELevelTileRole TileRole, const FLevelCell& Cell, const int32 TileSeed, const TSoftClassPtr<AActor>& Fallback)
{
	const int32 Block = Layout.GetBlockAt(Cell);
	const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
	// The style's set first, then the biome's, as for every piece.
	const FLevelTileQuery Query{TileRole, Layout.Blocks[Block].Kind, 1};
	const ULevelTile* Tile = LevelRoomPiecePrefabs::PickTile(Biome->Rooms, LevelRoomStyles::GetTileSet(Biome->Rooms, Style), Query, TileSeed);
	const TSoftClassPtr<AActor> Prefab = Tile ? Tile->Prefab : Fallback;
	AActor* Actor = Prefab.IsNull() ? nullptr : SpawnPiece(Prefab, FTransform(Geometry.GetCellLocation(Cell)));
	if (Actor)
	{
		FLevelPieceSpawner::ApplyColors(*Actor, GetRoomTheme(Style));
	}
	return Actor;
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
		// No spawn tile in the set: the grey hatch, so enemies still have somewhere to appear.
		const FLevelCell& Cell = SpawnTileCells[Index];
		if (const AActor* Actor = SpawnPointTile(ELevelTileRole::SpawnPoint, Cell, HashCombine(TileSeed, Index), ALevelGreySpawnHatch::StaticClass()))
		{
			AddSpawnPoints(Layout.GetBlockAt(Cell), *Actor);
		}
	}
}

void ALevelRoomsBuilder::SpawnRewardTiles()
{
	TSet<int32> WithPoints;
	for (const TPair<int32, TArray<FVector>>& Pair : CoreRewardPoints)
	{
		WithPoints.Add(Pair.Key);
	}
	const int32 TileSeed = HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomRewardTiles"))));
	RewardTileCells = LevelRoomPointTiles::PickRewardCells(Layout, WithPoints);
	for (int32 Index = 0; Index < RewardTileCells.Num(); ++Index)
	{
		// No reward tile in the set: none, the reward stands on the floor as before.
		const FLevelCell& Cell = RewardTileCells[Index];
		if (const AActor* Actor = SpawnPointTile(ELevelTileRole::RewardPoint, Cell, HashCombine(TileSeed, Index), TSoftClassPtr<AActor>()))
		{
			const TArray<FTransform> Points = LevelTilePoints::Collect(Actor->GetClass()).Rewards;
			if (!Points.IsEmpty())
			{
				TileRewardPoints.Add(Cell, (Points[0] * Actor->GetActorTransform()).GetLocation());
			}
		}
	}
}

FVector ALevelRoomsBuilder::GetRewardLocation(const int32 RewardIndex) const
{
	const FLevelRewardSpot& Reward = Layout.Rewards[RewardIndex];
	const FVector Centre = Geometry.GetCellLocation(Reward.Cell);
	if (Reward.Kind == ELevelRewardKind::Elevator)
	{
		return Centre;
	}
	const int32 Block = Layout.GetBlockAt(Reward.Cell);
	if (const TArray<FVector>* Points = CoreRewardPoints.Find(Block))
	{
		// The core's points in turn, by the rewards of the room before this one.
		int32 Turn = 0;
		for (int32 Index = 0; Index < RewardIndex; ++Index)
		{
			const FLevelRewardSpot& Other = Layout.Rewards[Index];
			Turn += Other.Kind != ELevelRewardKind::Elevator && Layout.GetBlockAt(Other.Cell) == Block ? 1 : 0;
		}
		return Points->IsValidIndex(Turn) ? (*Points)[Turn] : Centre;
	}
	const FVector* OnTile = TileRewardPoints.Find(Reward.Cell);
	return OnTile ? *OnTile : Centre;
}

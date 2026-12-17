// ALevelRoomsBuilder: point tiles apart from the cores (LevelGenerationRules B4a, B6) — spawn tiles on the fight blocks'
// cells, picked by the level seed on every machine; the server's arenas take their spawn points.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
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

AActor* ALevelRoomsBuilder::SpawnPointTile(const ELevelTileRole TileRole, const FLevelCell& Cell, const int32 TileSeed)
{
	const int32 Block = Layout.GetBlockAt(Cell);
	// The room style's set, as for every piece.
	const FLevelTileQuery Query{TileRole, Layout.Blocks[Block].Kind, 1};
	const ULevelTile* Tile = LevelRoomPiecePrefabs::PickTile(LevelRoomStyles::GetTileSet(GetRoomStyle(Block)), Query, TileSeed);
	AActor* Actor = !Tile || Tile->Prefab.IsNull() ? nullptr : SpawnPiece(Tile->Prefab, FTransform(Geometry.GetCellLocation(Cell)));
	if (Actor)
	{
		FLevelPieceSpawner::ApplyColors(*Actor, GetThemeColors());
		FLevelPieceSpawner::ApplyLamps(*Actor, Biome ? Biome->Theme.Get() : nullptr);
	}
	return Actor;
}

void ALevelRoomsBuilder::SpawnPointTiles()
{
	const int32 TileSeed = LevelSeeds::Salt(Layout.Seed, TEXT("LevelRoomPointTiles"));
	SpawnTileCells = LevelRoomPointTiles::PickSpawnCells(Layout, Occupancy.GetCells(), Rooms.PointTiles, TileSeed);
	for (int32 Index = 0; Index < SpawnTileCells.Num(); ++Index)
	{
		const FLevelCell& Cell = SpawnTileCells[Index];
		Occupancy.Claim({Cell}, ELevelTileRole::SpawnPoint);
		if (const AActor* Actor = SpawnPointTile(ELevelTileRole::SpawnPoint, Cell, HashCombine(TileSeed, Index)))
		{
			AddSpawnPoints(Layout.GetBlockAt(Cell), *Actor);
		}
		else
		{
			ReportMissingTile(ELevelTileRole::SpawnPoint, GetRoomStyle(Layout.GetBlockAt(Cell)));
		}
	}
}

void ALevelRoomsBuilder::SpawnRewardTiles()
{
	TMap<int32, int32> CorePoints;
	for (const auto& Pair : CoreRewardPoints)
	{
		CorePoints.Add(Pair.Key, Pair.Value.Num());
	}
	const int32 TileSeed = LevelSeeds::Salt(Layout.Seed, TEXT("LevelRoomRewardTiles"));
	RewardTileCells = LevelRoomPointTiles::PickRewardCells(Layout, CorePoints);
	for (int32 Index = 0; Index < RewardTileCells.Num(); ++Index)
	{
		const FLevelCell& Cell = RewardTileCells[Index];
		Occupancy.Claim({Cell}, ELevelTileRole::RewardPoint);
		const AActor* Actor = SpawnPointTile(ELevelTileRole::RewardPoint, Cell, HashCombine(TileSeed, Index));
		if (ULevelRewardPointComponent* Point = Actor ? Actor->FindComponentByClass<ULevelRewardPointComponent>() : nullptr)
		{
			TileRewardPoints.Add(Cell, Point);
		}
		else
		{
			ReportMissingTile(ELevelTileRole::RewardPoint, GetRoomStyle(Layout.GetBlockAt(Cell)));
		}
	}
}

ULevelRewardPointComponent* ALevelRoomsBuilder::GetRewardPoint(const int32 RewardIndex) const
{
	const FLevelRewardSpot& Reward = Layout.Rewards[RewardIndex];
	const int32 Block = Layout.GetBlockAt(Reward.Cell);
	if (Reward.Kind == ELevelRewardKind::Elevator)
	{
		return nullptr;
	}
	if (const TArray<TWeakObjectPtr<ULevelRewardPointComponent>>* Points = CoreRewardPoints.Find(Block))
	{
		// The core's points in turn, by the rewards of the room before this one.
		int32 Turn = 0;
		for (int32 Index = 0; Index < RewardIndex; ++Index)
		{
			const FLevelRewardSpot& Other = Layout.Rewards[Index];
			Turn += Other.Kind != ELevelRewardKind::Elevator && Layout.GetBlockAt(Other.Cell) == Block ? 1 : 0;
		}
		if (Points->IsValidIndex(Turn))
		{
			return (*Points)[Turn].Get();
		}
	}
	return TileRewardPoints.FindRef(Reward.Cell).Get();
}

FVector ALevelRoomsBuilder::GetRewardLocation(const int32 RewardIndex) const
{
	const ULevelRewardPointComponent* Point = GetRewardPoint(RewardIndex);
	return Point ? Point->GetComponentLocation() : Geometry.GetCellLocation(Layout.Rewards[RewardIndex].Cell);
}

FLevelArenaReward ALevelRoomsBuilder::MakeReward(const int32 Index) const
{
	FLevelArenaReward Reward;
	Reward.Point = GetRewardPoint(Index);
	Reward.Quality = Layout.Rewards[Index].Quality;
	Reward.Seed = LevelSeeds::MakeContainerSeed(Layout.Seed, Index);
	return Reward;
}

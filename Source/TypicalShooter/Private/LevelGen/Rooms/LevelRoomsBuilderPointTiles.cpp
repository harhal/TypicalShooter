// ALevelRoomsBuilder: point tiles apart from the cores (LevelGenerationRules B4a, B6) — spawn tiles on the fight blocks'
// cells, picked by the level seed on every machine; the server's arenas take their spawn points.

#include "LevelGen/LevelRewardContainers.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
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
	const TSoftClassPtr<ALevelTileActor> Tile = LevelRoomPiecePrefabs::PickTile(LevelRoomStyles::GetTileSet(GetRoomStyle(Block)), Query, TileSeed);
	AActor* Actor = Tile.IsNull() ? nullptr : SpawnPiece(Tile, FTransform(Geometry.GetCellLocation(Cell)));
	if (Actor)
	{
		FLevelPieceSpawner::ApplyColors(*Actor, GetThemeColors());
		FLevelPieceSpawner::ApplyLamps(*Actor, Biome ? Biome->Theme.Get() : nullptr);
	}
	return Actor;
}

TMap<int32, int32> ALevelRoomsBuilder::GetSpawnTileCounts() const
{
	// By the arena's style (TileOccupancy R4a); a missing style reports its missing tiles, the count stays the default.
	TMap<int32, int32> Counts;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		if (LevelRoomPointTiles::IsFightBlock(Layout, Block))
		{
			const ULevelArenaStyle* Style = GetArenaStyle(Block);
			const int32 Wanted = (Style ? Style : GetDefault<ULevelArenaStyle>())->GetSpawnTileCount(Layout.Blocks[Block].Kind);
			// The core's SpawnPoint cells are spawn places of their own (CoreEditor R2).
			const int32 CoreSpawns = LevelRoomCores::CountCells(CorePlacements, Block, ELevelTileCellRole::SpawnPoint);
			Counts.Add(Block, FMath::Max(0, Wanted - CoreSpawns));
		}
	}
	return Counts;
}

void ALevelRoomsBuilder::SpawnPointTiles()
{
	const int32 TileSeed = LevelSeeds::Salt(Layout.Seed, ELevelSeedStream::LevelRoomPointTiles);
	SpawnTileCells = LevelRoomPointTiles::PickSpawnCells(Layout, Occupancy.GetCells(), GetSpawnTileCounts(), TileSeed);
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
	const int32 TileSeed = LevelSeeds::Salt(Layout.Seed, ELevelSeedStream::LevelRoomRewardTiles);
	const TArray<FLevelRewardTile> Tiles = LevelRoomPointTiles::PlaceRewardTiles(Layout, CorePoints, Occupancy);
	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		const FLevelCell& Cell = Tiles[Index].Cell;
		RewardTileCells.Add(Cell);
		const AActor* Actor = SpawnPointTile(ELevelTileRole::RewardPoint, Cell, HashCombine(TileSeed, Index));
		if (ULevelRewardPointComponent* Point = Actor ? Actor->FindComponentByClass<ULevelRewardPointComponent>() : nullptr)
		{
			TileRewardPoints.Add(Tiles[Index].Reward, Point);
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
	if (const TArray<TWeakObjectPtr<ULevelRewardPointComponent>>* Points = CoreRewardPoints.Find(Block))
	{
		// The core's points in turn, by the rewards of the room before this one.
		int32 Turn = 0;
		for (int32 Index = 0; Index < RewardIndex; ++Index)
		{
			Turn += Layout.GetBlockAt(Layout.Rewards[Index].Cell) == Block ? 1 : 0;
		}
		if (Points->IsValidIndex(Turn))
		{
			return (*Points)[Turn].Get();
		}
	}
	return TileRewardPoints.FindRef(RewardIndex).Get();
}

FVector ALevelRoomsBuilder::GetRewardLocation(const int32 RewardIndex) const
{
	const ULevelRewardPointComponent* Point = GetRewardPoint(RewardIndex);
	return Point ? Point->GetComponentLocation() : Geometry.GetCellLocation(Layout.Rewards[RewardIndex].Cell);
}

namespace LevelRoomsBuilderRewards
{
	static ELevelRewardPlace GetPlace(const FLevelRoomLayout& Layout, const FLevelRewardSpot& Reward)
	{
		switch (Reward.Kind)
		{
		case ELevelRewardKind::Upgraded: return ELevelRewardPlace::Upgraded;
		case ELevelRewardKind::RewardRoom: return ELevelRewardPlace::RewardRoom;
		case ELevelRewardKind::Boss: return ELevelRewardPlace::Boss;
		default: return Layout.Blocks[Reward.Block].Kind == ELevelRoomKind::SmallArena ? ELevelRewardPlace::SmallArena : ELevelRewardPlace::BigArena;
		}
	}
}

FLevelArenaReward ALevelRoomsBuilder::MakeReward(const int32 Index) const
{
	FLevelArenaReward Reward;
	Reward.Point = GetRewardPoint(Index);
	Reward.Quality = Layout.Rewards[Index].Quality;
	Reward.Seed = LevelSeeds::MakeContainerSeed(Layout.Seed, Index);
	if (Biome->RewardContainers)
	{
		Reward.ContainerClass = Biome->RewardContainers->PickContainer(LevelRoomsBuilderRewards::GetPlace(Layout, Layout.Rewards[Index]), Reward.Seed);
	}
	return Reward;
}

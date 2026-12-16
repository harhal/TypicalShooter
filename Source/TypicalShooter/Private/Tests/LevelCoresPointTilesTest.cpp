// Cells of the spawn and reward point tiles placed apart from cores (LevelGenerationRules B4a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AllOf.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelRoomsTestFixture.h"

namespace LevelCoresPointTilesTest
{
	int32 DoorDistance(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell)
	{
		int32 Nearest = MAX_int32;
		for (const int32 Index : Layout.GetDoorsOf(Block))
		{
			const FLevelDoor& Door = Layout.Doors[Index];
			const FLevelCell DoorCell = Door.BlockA == Block ? Door.Cell : Door.GetOtherCell();
			Nearest = FMath::Min(Nearest, UHhGridFunctions::GetHexDistance(Cell.Hex, DoorCell.Hex) + FMath::Abs(Cell.Layer - DoorCell.Layer));
		}
		return Nearest;
	}

	bool IsRewardCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		return Layout.Rewards.ContainsByPredicate([&Cell](const FLevelRewardSpot& Spot) { return Spot.Cell == Cell; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresPointTilesTest, "TypicalShooter.LevelCores.PointTiles", LevelRoomsTest::Flags)
bool FLevelCoresPointTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresPointTilesTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::OneLayer, ELevelRoomHeight::TwoLayer});
	TestTrue(TEXT("Defaults: some per cell, at least one per arena"), Params.PointTiles.SpawnPerCell > 0.f && Params.PointTiles.MinSpawnPerArena >= 1);
	int32 Arenas = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		// The first cell of every arena is taken by a core.
		TSet<FLevelCell> Taken;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			if (Block.IsArena())
			{
				Taken.Add(Block.Cells[0]);
			}
		}
		const TArray<FLevelCell> Spawns = LevelRoomPointTiles::PickSpawnCells(Layout, Taken, Params.PointTiles, Seed);
		TestTrue(FString::Printf(TEXT("Seed %d: same cells again"), Seed), LevelRoomPointTiles::PickSpawnCells(Layout, Taken, Params.PointTiles, Seed) == Spawns);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const FLevelBlock& Arena = Layout.Blocks[Block];
			const TArray<FLevelCell> Mine = Spawns.FilterByPredicate([&](const FLevelCell& Cell) { return Layout.GetBlockAt(Cell) == Block; });
			const FString What = FString::Printf(TEXT("Seed %d block %d"), Seed, Block);
			TestEqual(What + TEXT(": a fight block is an arena (corridors have no encounter)"), LevelRoomPointTiles::IsFightBlock(Layout, Block), Arena.IsArena());
			if (!LevelRoomPointTiles::IsFightBlock(Layout, Block))
			{
				TestEqual(What + TEXT(": spawn tiles only on arenas"), Mine.Num(), 0);
				continue;
			}
			++Arenas;
			TArray<FLevelCell> Free = Arena.Cells.FilterByPredicate([&](const FLevelCell& Cell)
			{
				return !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell) && !Taken.Contains(Cell) && !IsRewardCell(Layout, Cell);
			});
			const int32 Wanted = FMath::Max(Params.PointTiles.MinSpawnPerArena, FMath::RoundToInt32(Params.PointTiles.SpawnPerCell * Arena.Cells.Num()));
			TestEqual(What + TEXT(": as many as wanted, as far as there are free cells"), Mine.Num(), FMath::Min(Wanted, Free.Num()));
			int32 NearestPicked = MAX_int32;
			for (const FLevelCell& Cell : Mine)
			{
				TestTrue(What + TEXT(": on a free cell"), Free.Contains(Cell));
				NearestPicked = FMath::Min(NearestPicked, DoorDistance(Layout, Block, Cell));
			}
			for (const FLevelCell& Cell : Free)
			{
				TestTrue(What + TEXT(": no free cell left is farther from the doors"), Mine.Contains(Cell) || DoorDistance(Layout, Block, Cell) <= NearestPicked);
			}
		}

		// Reward tiles: on every reward's cell, unless its room has reward points (a core's); none in an elevator's cab.
		const TArray<FLevelCell> All = LevelRoomPointTiles::PickRewardCells(Layout, {});
		for (const FLevelRewardSpot& Spot : Layout.Rewards)
		{
			if (Spot.Kind != ELevelRewardKind::Elevator)
			{
				TestTrue(FString::Printf(TEXT("Seed %d: a reward tile on the reward's cell"), Seed), All.Contains(Spot.Cell));
			}
		}
		TestTrue(FString::Printf(TEXT("Seed %d: reward tiles only on reward cells, not elevators'"), Seed),
			Algo::AllOf(All, [&Layout](const FLevelCell& Cell)
			{
				return Layout.Rewards.ContainsByPredicate([&Cell](const FLevelRewardSpot& Spot) { return Spot.Cell == Cell && Spot.Kind != ELevelRewardKind::Elevator; });
			}));
		if (!Layout.Rewards.IsEmpty())
		{
			const int32 Covered = Layout.GetBlockAt(Layout.Rewards[0].Cell);
			TestFalse(FString::Printf(TEXT("Seed %d: none in a room with reward points"), Seed),
				LevelRoomPointTiles::PickRewardCells(Layout, {{Covered, 99}}).ContainsByPredicate([&](const FLevelCell& Cell) { return Layout.GetBlockAt(Cell) == Covered; }));
		}
	}
	TestTrue(TEXT("Fight blocks were checked"), Arenas > 20);
	return true;
}

#endif

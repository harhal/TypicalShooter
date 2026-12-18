// Cells of the spawn and reward point tiles placed apart from cores (LevelGenerationRules B4a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AllOf.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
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
		// As the arena styles would ask: 2 in a small arena, 4 in a big one; every third arena is left out and gets none.
		TMap<int32, int32> Counts;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].IsArena() && Block % 3 != 0)
			{
				Counts.Add(Block, Layout.Blocks[Block].Kind == ELevelRoomKind::BigArena ? 4 : 2);
			}
		}
		const TArray<FLevelCell> Spawns = LevelRoomPointTiles::PickSpawnCells(Layout, Taken, Counts, Seed);
		TestTrue(FString::Printf(TEXT("Seed %d: same cells again"), Seed), LevelRoomPointTiles::PickSpawnCells(Layout, Taken, Counts, Seed) == Spawns);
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
			const int32 Wanted = Counts.FindRef(Block);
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

		// Reward tiles: on every reward's cell (nothing taken), unless its room has reward points (a core's); none in an
		// elevator's cab.
		FLevelCellOccupancy Free;
		const TArray<FLevelRewardTile> All = LevelRoomPointTiles::PlaceRewardTiles(Layout, {}, Free);
		for (int32 Reward = 0; Reward < Layout.Rewards.Num(); ++Reward)
		{
			const FLevelRewardSpot& Spot = Layout.Rewards[Reward];
			const FLevelRewardTile* Tile = All.FindByPredicate([Reward](const FLevelRewardTile& Found) { return Found.Reward == Reward; });
			if (Spot.Kind == ELevelRewardKind::Elevator)
			{
				TestNull(FString::Printf(TEXT("Seed %d: no reward tile for an elevator"), Seed), Tile);
			}
			else if (TestNotNull(FString::Printf(TEXT("Seed %d: a reward tile for the reward"), Seed), Tile))
			{
				TestTrue(FString::Printf(TEXT("Seed %d: on the reward's own cell"), Seed), Tile->Cell == Spot.Cell);
			}
		}
		if (!Layout.Rewards.IsEmpty())
		{
			const int32 Covered = Layout.GetBlockAt(Layout.Rewards[0].Cell);
			FLevelCellOccupancy Empty;
			TestFalse(FString::Printf(TEXT("Seed %d: none in a room with reward points"), Seed),
				LevelRoomPointTiles::PlaceRewardTiles(Layout, {{Covered, 99}}, Empty).ContainsByPredicate([&](const FLevelRewardTile& Tile) { return Layout.GetBlockAt(Tile.Cell) == Covered; }));
		}
	}
	TestTrue(TEXT("Fight blocks were checked"), Arenas > 20);
	return true;
}

#endif

// Tests for the boss arena in the level plan (BossArena R1-R4): one dead end after every big arena, the main route leads to
// it, the main exit stands at a corridor of the same zone and the way back to it stays free.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "LevelRoomsTestFixture.h"

namespace BossArenaPlanTest
{
	void CheckPlace(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
	{
		const FString What = FString::Printf(TEXT("Seed %d: "), Layout.Seed);
		const FLevelBlock& Arena = Layout.Blocks[Layout.BossArena];
		Test.TestEqual(What + TEXT("in the last zone"), Arena.Zone, Params.ArenaCount);
		Test.TestTrue(What + TEXT("room for a fight"), LevelRoomShapes::HasFatCore(Arena.Cells));
		const TArray<int32> Linked = Layout.GetLinkedBlocks(Layout.BossArena);
		if (Test.TestEqual(What + TEXT("a dead end"), Linked.Num(), 1))
		{
			Test.TestTrue(What + TEXT("entered from a corridor"), Layout.Blocks[Linked[0]].IsCorridor());
			const FLevelDoor& Door = Layout.Doors[Layout.FindDoor(Layout.BossArena, Linked[0])];
			Test.TestEqual(What + TEXT("behind an arena door"), Door.State, ELevelDoorState::Arena);
		}
		Test.TestFalse(What + TEXT("no reward but the boss's, no puzzles"),
			Layout.Rewards.ContainsByPredicate([&Layout](const FLevelRewardSpot& Spot) { return Spot.Block == Layout.BossArena && Spot.Kind != ELevelRewardKind::Boss; })
			|| Layout.Puzzles.ContainsByPredicate([&Layout](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Block == Layout.BossArena; }));
		for (const int32 Big : Layout.BigArenas)
		{
			Test.TestFalse(What + TEXT("after every big arena"),
				LevelRoomsTest::Reaches(Layout, Layout.BossArena, [](const FLevelDoor& Passage) { return Passage.IsConnection() && !Passage.bBypass; }, Big));
		}
	}

	void CheckExit(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
	{
		const FString What = FString::Printf(TEXT("Seed %d: "), Layout.Seed);
		Test.TestEqual(What + TEXT("the main exit in the last zone"), Layout.Blocks[Layout.MainExit].Zone, Params.ArenaCount);
		const TArray<int32> Linked = Layout.GetLinkedBlocks(Layout.MainExit);
		Test.TestTrue(What + TEXT("the main exit at a corridor"), Linked.Num() == 1 && Layout.Blocks[Linked[0]].IsCorridor());
		// A door held open by an element shuts once it is taken: none on the way back with the card.
		const auto StaysFree = [](const FLevelDoor& Door) { return LevelRoomGraph::IsFreePassage(Door) && !Door.bHeldOpen; };
		Test.TestTrue(What + TEXT("the way from the boss to the main exit stays free"),
			LevelRoomGraph::FindDistances(Layout, Layout.BossArena, StaysFree).Contains(Layout.MainExit));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaPlanTest, "TypicalShooter.BossArena.Plan", LevelRoomsTest::Flags)
bool FBossArenaPlanTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.Power.MainRouteShare = 1.f;
	int32 Built = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		++Built;
		if (!TestEqual(FString::Printf(TEXT("Seed %d: one boss arena"), Seed), LevelRoomsTest::CountKind(Layout, ELevelRoomKind::BossArena), 1)
			|| !TestTrue(FString::Printf(TEXT("Seed %d: the layout knows it"), Seed), Layout.Blocks.IsValidIndex(Layout.BossArena)))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("Seed %d: the main route leads to it"), Seed), !Layout.MainRoute.IsEmpty() && Layout.MainRoute.Last() == Layout.BossArena);
		BossArenaPlanTest::CheckPlace(*this, Layout, Params);
		BossArenaPlanTest::CheckExit(*this, Layout, Params);
	}
	TestTrue(TEXT("Most seeds fit"), Built * 4 >= LevelRoomsTest::SeedCount * 3);
	return true;
}

#endif

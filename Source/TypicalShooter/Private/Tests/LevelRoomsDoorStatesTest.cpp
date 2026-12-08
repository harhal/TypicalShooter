// Tests for door states: free route, loops, mechanism bypasses with keys, broken doors (LevelRooms R7, R8, R15-R17).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

namespace LevelRoomsDoorStatesTest
{
	struct FCounts
	{
		int32 Built = 0;
		int32 WithBypass = 0;
		int32 WithBroken = 0;
		int32 BrokenAtArena = 0;
		int32 Unlocked = 0;
		int32 Open = 0;
	};

	void CheckRoute(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		const int32 Seed = Layout.Seed;
		const TMap<int32, int32> All = LevelRoomGraph::FindDistances(Layout, Layout.Entrance, LevelRoomGraph::AnyConnection);
		Test.TestEqual(FString::Printf(TEXT("Seed %d: every block reachable with all doors open (R15)"), Seed), All.Num(), Layout.Blocks.Num());
		Test.TestTrue(FString::Printf(TEXT("Seed %d: main exit on the free route"), Seed),
			LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::IsFreePassage));
		for (const int32 Arena : Layout.BigArenas)
		{
			Test.TestFalse(FString::Printf(TEXT("Seed %d: free route passes every big arena (R16)"), Seed),
				LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::IsFreePassage, Arena));
		}
	}

	void CheckMechanisms(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		const int32 Seed = Layout.Seed;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			if (Door.State != ELevelDoorState::Mechanism)
			{
				continue;
			}
			const FLevelMechanismSpot* Mechanism = Layout.Mechanisms.FindByPredicate([&Layout, &Door](const FLevelMechanismSpot& Spot)
			{
				return Layout.Doors.IsValidIndex(Spot.Door) && &Layout.Doors[Spot.Door] == &Door;
			});
			if (!Test.TestNotNull(FString::Printf(TEXT("Seed %d: mechanism door has its mechanism"), Seed), Mechanism))
			{
				continue;
			}
			const int32 Side = Layout.GetBlockAt(Mechanism->Cell);
			const int32 Other = Door.GetOtherBlock(Side);
			Test.TestTrue(FString::Printf(TEXT("Seed %d: mechanism next to its door"), Seed), Door.Joins(Side) && Mechanism->Cell == Door.Cell);
			Test.TestTrue(FString::Printf(TEXT("Seed %d: mechanism on the player's (lower zone) side"), Seed),
				Layout.Blocks[Side].Zone < Layout.Blocks[Other].Zone);
			Test.TestTrue(FString::Printf(TEXT("Seed %d: mechanism side on the free route"), Seed),
				LevelRoomsTest::Reaches(Layout, Side, LevelRoomGraph::IsFreePassage));
			if (Mechanism->KeyBlock != INDEX_NONE)
			{
				Test.TestTrue(FString::Printf(TEXT("Seed %d: key not past the lock (R17)"), Seed),
					Layout.Blocks[Mechanism->KeyBlock].Zone <= Layout.Blocks[Side].Zone);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: key on the free route (R17)"), Seed),
					LevelRoomsTest::Reaches(Layout, Mechanism->KeyBlock, LevelRoomGraph::IsFreePassage));
			}
		}
	}

	void CountDoors(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		bool bBypass = false;
		bool bBroken = false;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			const FLevelBlock& A = Layout.Blocks[Door.BlockA];
			const FLevelBlock& B = Layout.Blocks[Door.BlockB];
			bBypass |= Door.State == ELevelDoorState::Mechanism;
			Counts.Unlocked += Door.State == ELevelDoorState::Unlocked ? 1 : 0;
			Counts.Open += Door.State == ELevelDoorState::Open ? 1 : 0;
			if (Door.State == ELevelDoorState::Broken)
			{
				bBroken = true;
				Counts.BrokenAtArena += A.IsArena() || B.IsArena() ? 1 : 0;
				Test.TestFalse(FString::Printf(TEXT("Seed %d: broken door between unlinked blocks"), Seed),
					Layout.GetLinkedBlocks(Door.BlockA).Contains(Door.BlockB));
			}
			if (A.IsArena() || B.IsArena())
			{
				const bool bDeadEnd = A.IsArenaDeadEnd() || B.IsArenaDeadEnd();
				Test.TestTrue(FString::Printf(TEXT("Seed %d: arena doors are arena-locked or broken"), Seed),
					bDeadEnd || Door.State == ELevelDoorState::Arena || Door.State == ELevelDoorState::Broken);
			}
			if (Door.Joins(Layout.Entrance))
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: the entrance door is open"), Seed), Door.State, ELevelDoorState::Open);
			}
		}
		Counts.WithBypass += bBypass ? 1 : 0;
		Counts.WithBroken += bBroken ? 1 : 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorStatesTest, "TypicalShooter.LevelRooms.DoorStates", LevelRoomsTest::Flags)
bool FLevelRoomsDoorStatesTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsDoorStatesTest;
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	FCounts Counts;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		++Counts.Built;
		CheckRoute(*this, Layout);
		CheckMechanisms(*this, Layout);
		CountDoors(*this, Layout, Counts);
	}
	AddInfo(FString::Printf(TEXT("%d plans: %d with a bypass, %d with broken doors (%d at arenas), %d unlocked / %d open doors"),
		Counts.Built, Counts.WithBypass, Counts.WithBroken, Counts.BrokenAtArena, Counts.Unlocked, Counts.Open));
	TestTrue(TEXT("Most levels have a way around an arena"), Counts.WithBypass * 2 >= Counts.Built);
	TestTrue(TEXT("Most levels have broken doors"), Counts.WithBroken * 4 >= Counts.Built * 3);
	TestTrue(TEXT("Broken doors show arenas"), Counts.BrokenAtArena > 0);
	TestTrue(TEXT("Both open and unlocked doors"), Counts.Unlocked > 0 && Counts.Open > 0);

	FLevelRoomsParams NoExtras = Params;
	NoExtras.BypassCount = 0;
	NoExtras.BrokenDoorShare = 0.f;
	FLevelRoomLayout Layout;
	if (TestTrue(TEXT("Plan fits"), LevelRoomsTest::BuildWithDoors(1, NoExtras, Layout) || LevelRoomsTest::BuildWithDoors(2, NoExtras, Layout)))
	{
		// Puzzle mechanisms (ArenaPuzzles) may remain: they open no door.
		const bool bDoorMechanisms = Layout.Mechanisms.ContainsByPredicate([](const FLevelMechanismSpot& Spot) { return Spot.Door != INDEX_NONE; });
		TestTrue(TEXT("No door mechanisms and broken doors when turned off"), !bDoorMechanisms && !Layout.Doors.ContainsByPredicate(
			[](const FLevelDoor& Door) { return Door.State == ELevelDoorState::Broken || Door.State == ELevelDoorState::Mechanism; }));
	}
	return true;
}

#endif

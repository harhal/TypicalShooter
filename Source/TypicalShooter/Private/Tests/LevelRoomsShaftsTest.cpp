// Tests for elevator shafts: the entrance / main exit are columns over every layer with one door (LevelGenerationRules A1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "LevelGen/Rooms/LevelRoomVertical.h"

namespace LevelRoomsShaftsTest
{
	/** Shaft checks for Block; adds the door's layer to DoorLayers. */
	void CheckShaft(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const int32 Block, TSet<int32>& DoorLayers)
	{
		const int32 Seed = Layout.Seed;
		const FLevelBlock& Shaft = Layout.Blocks[Block];
		Test.TestTrue(FString::Printf(TEXT("Seed %d: a shaft block"), Seed), Shaft.IsShaft());
		Test.TestEqual(FString::Printf(TEXT("Seed %d: a cell on every layer"), Seed), Shaft.Cells.Num(), Layout.Space.LayerCount);
		Test.TestTrue(FString::Printf(TEXT("Seed %d: one column"), Seed), LevelRoomShapes::IsColumn(Shaft.Cells));
		const TArray<int32> Doors = Layout.GetDoorsOf(Block);
		if (!Test.TestEqual(FString::Printf(TEXT("Seed %d: one door"), Seed), Doors.Num(), 1))
		{
			return;
		}
		const FLevelDoor& Door = Layout.Doors[Doors[0]];
		const FLevelCell Cell = Door.BlockA == Block ? Door.Cell : Door.GetOtherCell();
		Test.TestFalse(FString::Printf(TEXT("Seed %d: through a face"), Seed), LevelCells::IsVertical(Door.Dir));
		Test.TestEqual(FString::Printf(TEXT("Seed %d: the elevator cell is the door's"), Seed), Layout.GetElevatorCell(Block), Cell);
		DoorLayers.Add(Cell.Layer);
		for (const FLevelCell& ShaftCell : Shaft.Cells)
		{
			Test.TestFalse(FString::Printf(TEXT("Seed %d: no grate in a shaft"), Seed), Layout.IsGrate(ShaftCell));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsEntranceTest, "TypicalShooter.LevelRooms.Shafts.Entrance", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsEntranceTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.GrateShare = 1.f;
	int32 Built = 0;
	TSet<int32> DoorLayers;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		++Built;
		LevelRooms::PlaceGrates(Layout, Params.GrateShare);
		LevelRoomsShaftsTest::CheckShaft(*this, Layout, Layout.Entrance, DoorLayers);
	}
	TestTrue(TEXT("Most seeds fit"), Built * 4 >= LevelRoomsTest::SeedCount * 3);
	TestTrue(TEXT("The door is not always on one layer"), DoorLayers.Num() > 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsMainExitTest, "TypicalShooter.LevelRooms.Shafts.MainExit", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsMainExitTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.GrateShare = 1.f;
	int32 Built = 0;
	TSet<int32> DoorLayers;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		++Built;
		LevelRooms::PlaceGrates(Layout, Params.GrateShare);
		LevelRoomsShaftsTest::CheckShaft(*this, Layout, Layout.MainExit, DoorLayers);
		TestNotEqual(FString::Printf(TEXT("Seed %d: the exit shaft is not the entrance's"), Seed),
			Layout.Blocks[Layout.MainExit].Cells[0].Hex, Layout.Blocks[Layout.Entrance].Cells[0].Hex);
	}
	TestTrue(TEXT("Most seeds fit"), Built * 4 >= LevelRoomsTest::SeedCount * 3);
	TestTrue(TEXT("The door is not always on one layer"), DoorLayers.Num() > 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsSeedsTest, "TypicalShooter.LevelRooms.Shafts.Seeds", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsSeedsTest::RunTest(const FString& Parameters)
{
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Attempts = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		int32 Tries = 0;
		if (TestTrue(FString::Printf(TEXT("Seed %d: a level with both shafts"), Seed), LevelRooms::Generate(Params, Seed * 1000, 10, Layout, &Tries)))
		{
			TestTrue(FString::Printf(TEXT("Seed %d: entrance shaft"), Seed), Layout.Blocks[Layout.Entrance].IsShaft());
			TestTrue(FString::Printf(TEXT("Seed %d: exit shaft"), Seed), Layout.Blocks[Layout.MainExit].IsShaft());
		}
		Attempts += Tries;
	}
	AddInfo(FString::Printf(TEXT("%d attempts for %d levels"), Attempts, LevelRoomsTest::SeedCount));
	TestTrue(TEXT("Few retries"), Attempts <= LevelRoomsTest::SeedCount * 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsBonusElevatorTest, "TypicalShooter.LevelRooms.Shafts.BonusElevator", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsBonusElevatorTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.GrateShare = 1.f;
	int32 Elevators = 0;
	TSet<int32> DoorLayers;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		LevelRooms::PlaceGrates(Layout, Params.GrateShare);
		for (const FLevelBonusElevator& Elevator : Layout.BonusElevators)
		{
			++Elevators;
			LevelRoomsShaftsTest::CheckShaft(*this, Layout, Elevator.Block, DoorLayers);
			TestEqual(FString::Printf(TEXT("Seed %d: its door leads to its arena"), Seed), Layout.FindDoor(Elevator.Block, Elevator.Arena),
				Layout.GetDoorsOf(Elevator.Block).IsEmpty() ? INDEX_NONE : Layout.GetDoorsOf(Elevator.Block)[0]);
			const FLevelRewardSpot* Reward = Layout.Rewards.FindByPredicate([&Elevator](const FLevelRewardSpot& Spot)
			{
				return Spot.Block == Elevator.Arena && Spot.Kind == ELevelRewardKind::Elevator;
			});
			TestTrue(FString::Printf(TEXT("Seed %d: the boss reward lies at the door's layer"), Seed),
				Reward && Reward->Cell == Layout.GetElevatorCell(Elevator.Block));
		}
	}
	AddInfo(FString::Printf(TEXT("%d bonus elevators in %d seeds"), Elevators, LevelRoomsTest::SeedCount));
	TestTrue(TEXT("Bonus elevators still fit"), Elevators >= LevelRoomsTest::SeedCount / 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsEntranceFaceTest, "TypicalShooter.LevelRooms.Shafts.EntranceFace", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsEntranceFaceTest::RunTest(const FString& Parameters)
{
	// The entrance door looks where the previous level's exit door did (LevelGenerationRules A4).
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Attempts = 0;
	int32 Levels = 0;
	for (int32 Face = 0; Face < HexFaces::Num; ++Face)
	{
		Params.EntranceFace = Face;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			FLevelRoomLayout Layout;
			int32 Tries = 0;
			const bool bBuilt = LevelRooms::Generate(Params, Seed * 1000 + Face, 10, Layout, &Tries);
			Attempts += Tries;
			++Levels;
			if (!TestTrue(FString::Printf(TEXT("Face %d, seed %d: a level"), Face, Seed), bBuilt))
			{
				continue;
			}
			const FLevelDoor& Door = Layout.Doors[Layout.GetDoorsOf(Layout.Entrance)[0]];
			const ELevelCellDir Out = Door.BlockA == Layout.Entrance ? Door.Dir : LevelCells::Opposite(Door.Dir);
			TestEqual(FString::Printf(TEXT("Face %d, seed %d: the entrance door's face"), Face, Seed), static_cast<int32>(Out), Face);
		}
	}
	AddInfo(FString::Printf(TEXT("%d attempts for %d levels"), Attempts, Levels));
	TestTrue(TEXT("Few retries"), Attempts <= Levels * 2);
	return true;
}

#endif

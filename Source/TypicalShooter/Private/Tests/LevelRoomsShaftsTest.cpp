// Tests for elevator shafts: the entrance / main exit are columns over every layer with one door (LevelGenerationRules A1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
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

#endif

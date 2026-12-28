// Tests of leading corridors to an arena that already stands (ArenaCores R14).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRoomCorridorPath.h"
#include "Tests/LevelRoomsTestFixture.h"

namespace ArenaCoresCorridorTest
{
	const FLevelSizeRange Length = {2, 4};

	/** An empty level with a corridor at one edge of layer 0. */
	FLevelRoomLayout MakeLayout(const int32 Radius, const int32 LayerCount)
	{
		FLevelRoomLayout Layout;
		Layout.Space.Radius = Radius;
		Layout.Space.LayerCount = LayerCount;
		Layout.AddBlock(ELevelRoomKind::Corridor, {{-Radius, 0, 0}, {1 - Radius, 0, 0}}, 0);
		return Layout;
	}

	/** A big arena of seven cells around Center whose cell towards the corridor blocks the way. */
	int32 AddArena(FLevelRoomLayout& Layout, const FLevelCell& Center)
	{
		TArray<FLevelCell> Cells = LevelCells::GetFaceNeighbors(Center);
		Cells.Add(Center);
		const int32 Arena = Layout.AddBlock(ELevelRoomKind::BossArena, Cells, 0);
		Layout.Blocks[Arena].Blocking = {LevelCells::GetNeighbor(Center, ELevelCellDir::Left)};
		return Arena;
	}

	bool Lay(FLevelRoomLayout& Layout, const int32 Target, const int32 Seed)
	{
		LevelRooms::FLevelCorridorPathRequest Request;
		Request.From = {0};
		Request.Target = Target;
		Request.Length = Length;
		FRandomStream Random(Seed);
		return LevelRooms::LayCorridorTo(Layout, Request, Random);
	}

	/** Stairs lead straight on: each end has one neighbour in its corridor, the two on opposite sides, and no other door. */
	void CheckStairs(FAutomationTestBase& Test, const FString& Where, const FLevelRoomLayout& Layout)
	{
		for (const FLevelDoor& Door : Layout.Doors)
		{
			if (!LevelCells::IsVertical(Door.Dir))
			{
				Test.TestFalse(Where + TEXT(": no door on stairs"), Layout.IsStairCell(Door.Cell) || Layout.IsStairCell(Door.GetOtherCell()));
				continue;
			}
			const TArray<ELevelCellDir> Below = Layout.GetInnerFaces(Door.Cell);
			const TArray<ELevelCellDir> Above = Layout.GetInnerFaces(Door.GetOtherCell());
			Test.TestTrue(Where + TEXT(": stairs lead straight on"), Below.Num() == 1 && Above.Num() == 1 && LevelCells::Opposite(Below[0]) == Above[0]);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresCorridorReachesTest, "TypicalShooter.ArenaCores.Corridor.ReachesTheArena", LevelRoomsTest::Flags)
bool FArenaCoresCorridorReachesTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresCorridorTest;
	for (int32 Layer = 0; Layer < 3; ++Layer)
	{
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			const FString Where = FString::Printf(TEXT("Layer %d, seed %d"), Layer, Seed);
			FLevelRoomLayout Layout = MakeLayout(6, 3);
			const int32 Arena = AddArena(Layout, {4, 0, Layer});
			if (!TestTrue(Where + TEXT(": reached"), Lay(Layout, Arena, Seed)))
			{
				return false;
			}
			TestTrue(Where + TEXT(": one can walk there"), LevelRoomGraph::FindDistances(Layout, 0, LevelRoomGraph::AnyConnection).Contains(Arena));
			const TArray<int32> ArenaDoors = Layout.GetDoorsOf(Arena);
			if (TestEqual(Where + TEXT(": one door into the arena"), ArenaDoors.Num(), 1))
			{
				const FLevelDoor& Door = Layout.Doors[ArenaDoors[0]];
				TestEqual(Where + TEXT(": an arena door"), Door.State, ELevelDoorState::Arena);
				TestFalse(Where + TEXT(": on a passable cell"), Layout.IsBlockingCell(Door.Cell) || Layout.IsBlockingCell(Door.GetOtherCell()));
			}
			for (int32 Block = Arena + 1; Block < Layout.Blocks.Num(); ++Block)
			{
				TestTrue(Where + TEXT(": corridors of a fair length"), Layout.Blocks[Block].IsCorridor() && Length.Contains(Layout.Blocks[Block].Cells.Num()));
			}
			CheckStairs(*this, Where, Layout);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresCorridorTouchingTest, "TypicalShooter.ArenaCores.Corridor.TouchingGetsADoor", LevelRoomsTest::Flags)
bool FArenaCoresCorridorTouchingTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresCorridorTest;
	FLevelRoomLayout Layout = MakeLayout(4, 1);
	const int32 Arena = Layout.AddBlock(ELevelRoomKind::BossArena, {{-2, 0, 0}, {-1, 0, 0}}, 0);
	TestTrue(TEXT("Joined"), Lay(Layout, Arena, 1));
	TestEqual(TEXT("No corridor was needed"), Layout.Blocks.Num(), 2);
	TestEqual(TEXT("A door"), Layout.Doors.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresCorridorNoWayTest, "TypicalShooter.ArenaCores.Corridor.NoWay", LevelRoomsTest::Flags)
bool FArenaCoresCorridorNoWayTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresCorridorTest;
	FLevelRoomLayout Layout = MakeLayout(4, 1);
	const int32 Arena = AddArena(Layout, {3, 0, 0});
	// A wall across the only layer.
	TArray<FLevelCell> Wall;
	for (int32 Row = -4; Row <= 4; ++Row)
	{
		if (Layout.IsFree({0, Row, 0}))
		{
			Wall.Add({0, Row, 0});
		}
	}
	Layout.AddBlock(ELevelRoomKind::SmallArena, Wall, 0);
	TestFalse(TEXT("There is no way"), Lay(Layout, Arena, 1));
	TestEqual(TEXT("Nothing was added"), Layout.Blocks.Num() + Layout.Doors.Num(), 3);
	return true;
}

#endif

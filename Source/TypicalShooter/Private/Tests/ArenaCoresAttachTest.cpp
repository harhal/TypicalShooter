// Tests of attaching a block of a ready shape (ArenaCores R1, R3, R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AnyOf.h"
#include "LevelGen/Rooms/LevelRoomTemplates.h"
#include "Tests/LevelRoomsTestFixture.h"

namespace ArenaCoresAttachTest
{
	using FTemplate = TArray<FLevelTileCell>;

	/** A lopsided shape of six cells: no turn of it looks like another. */
	FTemplate MakeLopsided()
	{
		FTemplate Cells;
		for (const FIntPoint& Offset : {FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(2, 0), FIntPoint(3, 0), FIntPoint(0, 1), FIntPoint(1, 1)})
		{
			Cells.Add({FHhAxialCoord(Offset.X, Offset.Y), ELevelTileCellRole::Free});
		}
		return Cells;
	}

	FTemplate MakeLine(const int32 Length)
	{
		FTemplate Cells;
		for (int32 Index = 0; Index < Length; ++Index)
		{
			Cells.Add({FHhAxialCoord(Index, 0), ELevelTileCellRole::Free});
		}
		return Cells;
	}

	/** An empty one layer level with one corridor over Corridor. */
	FLevelRoomLayout MakeLayout(const int32 Radius, const TArray<FLevelCell>& Corridor)
	{
		FLevelRoomLayout Layout;
		Layout.Space.Radius = Radius;
		Layout.Space.LayerCount = 1;
		Layout.AddBlock(ELevelRoomKind::Corridor, Corridor, 0);
		return Layout;
	}

	int32 Attach(FLevelRoomLayout& Layout, const FTemplate& Cells, const int32 Seed)
	{
		LevelRooms::FLevelTemplateRequest Request;
		Request.Cells = Cells;
		FRandomStream Random(Seed);
		return LevelRooms::AttachTemplate(Layout, 0, Request, Random);
	}

	/** Block's cells are the template's in one of its turns, somewhere. */
	bool HasShape(const FLevelBlock& Block, const FTemplate& Cells)
	{
		const TSet<FLevelCell> Have(Block.Cells);
		return Algo::AnyOf(Block.Cells, [&](const FLevelCell& Anchor)
		{
			for (int32 Steps = 0; Steps < HexFaces::Num; ++Steps)
			{
				TSet<FLevelCell> Wanted;
				for (const FLevelPlacedTileCell& Placed : LevelTileCells::Place(Cells, Anchor, Steps))
				{
					Wanted.Add(Placed.Cell);
				}
				if (Wanted.Num() == Have.Num() && Wanted.Includes(Have))
				{
					return true;
				}
			}
			return false;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresAttachWholeShapeTest, "TypicalShooter.ArenaCores.Attach.WholeShape", LevelRoomsTest::Flags)
bool FArenaCoresAttachWholeShapeTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresAttachTest;
	const FTemplate Cells = MakeLopsided();
	TSet<FString> Places;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout = MakeLayout(5, {{0, 0, 0}, {1, 0, 0}});
		const int32 Block = Attach(Layout, Cells, Seed);
		if (!TestTrue(FString::Printf(TEXT("Seed %d: attached"), Seed), Block != INDEX_NONE))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("Seed %d: exactly the template's cells"), Seed), HasShape(Layout.Blocks[Block], Cells));
		TestEqual(FString::Printf(TEXT("Seed %d: a big arena"), Seed), Layout.Blocks[Block].Kind, ELevelRoomKind::BigArena);
		if (TestEqual(FString::Printf(TEXT("Seed %d: one door"), Seed), Layout.Doors.Num(), 1))
		{
			TestTrue(FString::Printf(TEXT("Seed %d: it joins the corridor and the arena"), Seed), Layout.Doors[0].Joins(0) && Layout.Doors[0].Joins(Block));
			TestEqual(FString::Printf(TEXT("Seed %d: an arena door"), Seed), Layout.Doors[0].State, ELevelDoorState::Arena);
		}
		Places.Add(Layout.Blocks[Block].Cells[0].ToString());

		FLevelRoomLayout Again = MakeLayout(5, {{0, 0, 0}, {1, 0, 0}});
		Attach(Again, Cells, Seed);
		TestTrue(FString::Printf(TEXT("Seed %d: the same place again"), Seed), Again.Blocks.Last().Cells == Layout.Blocks[Block].Cells);
	}
	TestTrue(TEXT("Seeds differ in the place"), Places.Num() > 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresAttachOnlyPlaceTest, "TypicalShooter.ArenaCores.Attach.OnlyPlace", LevelRoomsTest::Flags)
bool FArenaCoresAttachOnlyPlaceTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresAttachTest;
	// Seven cells in all, four are the corridor's: a line of three is left.
	const TArray<FLevelCell> Corridor = {{0, -1, 0}, {1, -1, 0}, {0, 1, 0}, {-1, 1, 0}};
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout = MakeLayout(1, Corridor);
		TestTrue(FString::Printf(TEXT("Seed %d: the only place is found"), Seed), Attach(Layout, MakeLine(3), Seed) != INDEX_NONE);

		FLevelRoomLayout Full = MakeLayout(1, Corridor);
		TestEqual(FString::Printf(TEXT("Seed %d: a longer line fits nowhere"), Seed), Attach(Full, MakeLine(4), Seed), INDEX_NONE);
		TestEqual(FString::Printf(TEXT("Seed %d: nothing is left of it"), Seed), Full.Blocks.Num() + Full.Doors.Num(), 1);
		TestTrue(FString::Printf(TEXT("Seed %d: its cells are free"), Seed), Full.IsFree({0, 0, 0}));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresAttachPassableDoorTest, "TypicalShooter.ArenaCores.Attach.PassableDoor", LevelRoomsTest::Flags)
bool FArenaCoresAttachPassableDoorTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresAttachTest;
	FTemplate Cells = MakeLine(4);
	Cells[0].Role = ELevelTileCellRole::Solid;
	Cells[1].Role = ELevelTileCellRole::Cover;
	Cells[2].Role = ELevelTileCellRole::Walkable;
	int32 Refused = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout = MakeLayout(5, {{0, 0, 0}});
		const int32 Block = Attach(Layout, Cells, Seed);
		if (!TestTrue(FString::Printf(TEXT("Seed %d: attached"), Seed), Block != INDEX_NONE))
		{
			return false;
		}
		const TArray<FLevelCell> Blocking = Layout.Blocks[Block].Blocking;
		TestEqual(FString::Printf(TEXT("Seed %d: two cells block the way"), Seed), Blocking.Num(), 2);
		TestFalse(FString::Printf(TEXT("Seed %d: the door is on a passable cell"), Seed), Blocking.Contains(Layout.Doors[0].GetOtherCell()));

		// A corridor that touches a blocking cell gets no door there, not even a broken one.
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			const FLevelCell Beside = LevelCells::GetNeighbor(Blocking[0], LevelCells::FromIndex(Face));
			if (Layout.IsFree(Beside))
			{
				Layout.AddBlock(ELevelRoomKind::Corridor, {Beside}, 0);
				const ELevelCellDir Back = LevelCells::Opposite(LevelCells::FromIndex(Face));
				TestEqual(TEXT("No door from the corridor"), LevelRooms::AddDoor(Layout, Beside, Back, ELevelDoorState::Open), INDEX_NONE);
				TestEqual(TEXT("No door from the arena"), LevelRooms::AddDoor(Layout, Blocking[0], LevelCells::FromIndex(Face), ELevelDoorState::Broken), INDEX_NONE);
				++Refused;
				break;
			}
		}
	}
	TestTrue(TEXT("Doors were refused"), Refused > 0);
	return true;
}

#endif

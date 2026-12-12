// Tests for the level plan: entrance, zones, big arenas on the way, main exit, small arenas, layers (LevelRooms R3-R6, R9, R13, R15, R16).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AnyOf.h"
#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"

namespace LevelRoomsZonesTest
{
	void CheckArenaGates(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
	{
		const int32 Seed = Layout.Seed;
		Test.TestEqual(FString::Printf(TEXT("Seed %d: big arenas"), Seed), Layout.BigArenas.Num(), Params.ArenaCount);
		Test.TestEqual(FString::Printf(TEXT("Seed %d: one entrance"), Seed), LevelRoomsTest::CountKind(Layout, ELevelRoomKind::Entrance), 1);
		Test.TestEqual(FString::Printf(TEXT("Seed %d: one main exit"), Seed), LevelRoomsTest::CountKind(Layout, ELevelRoomKind::MainExit), 1);
		for (const int32 Elevator : {Layout.Entrance, Layout.MainExit})
		{
			const FLevelBlock& Block = Layout.Blocks[Elevator];
			Test.TestTrue(FString::Printf(TEXT("Seed %d: elevator of one cell or a shaft"), Seed),
				Block.IsShaft() ? LevelRoomShapes::IsColumn(Block.Cells) : Block.Cells.Num() == 1);
			Test.TestEqual(FString::Printf(TEXT("Seed %d: elevator with one door"), Seed), Layout.GetDoorsOf(Elevator).Num(), 1);
		}

		const TMap<int32, int32> Distances = LevelRoomGraph::FindDistances(Layout, Layout.Entrance, LevelRoomGraph::AnyConnection);
		Test.TestEqual(FString::Printf(TEXT("Seed %d: every block reachable (R15)"), Seed), Distances.Num(), Layout.Blocks.Num());
		int32 LastDistance = -1;
		for (const int32 Arena : Layout.BigArenas)
		{
			const FLevelBlock& Block = Layout.Blocks[Arena];
			Test.TestTrue(FString::Printf(TEXT("Seed %d: big arena size"), Seed), Params.BigArenaSize.Contains(Block.Cells.Num()));
			Test.TestTrue(FString::Printf(TEXT("Seed %d: big arena core"), Seed), LevelRoomShapes::HasFatCore(Block.Cells));
			Test.TestFalse(FString::Printf(TEXT("Seed %d: main exit only through every big arena (R16)"), Seed),
				LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::AnyConnection, Arena));
			Test.TestTrue(FString::Printf(TEXT("Seed %d: big arenas in order"), Seed), Distances.FindRef(Arena) > LastDistance);
			LastDistance = Distances.FindRef(Arena);
		}
		Test.TestTrue(FString::Printf(TEXT("Seed %d: main exit after the last arena"), Seed), Distances.FindRef(Layout.MainExit) > LastDistance);
	}

	void CheckBlocks(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
	{
		const int32 Seed = Layout.Seed;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const FLevelBlock& Block = Layout.Blocks[Id];
			Test.TestTrue(FString::Printf(TEXT("Seed %d: block %d connected (R2)"), Seed, Id),
				Block.IsShaft() ? LevelRoomShapes::IsColumn(Block.Cells) : LevelRoomShapes::IsConnected(Block.Cells));
			if (Block.IsCorridor())
			{
				Test.TestTrue(FString::Printf(TEXT("Seed %d: corridor %d is a chain (R3)"), Seed, Id), LevelRoomShapes::IsChain(Block.Cells));
				Test.TestTrue(FString::Printf(TEXT("Seed %d: corridor %d length (R3)"), Seed, Id), Params.CorridorLength.Contains(Block.Cells.Num()));
				Test.TestTrue(FString::Printf(TEXT("Seed %d: corridor %d links two blocks (R3)"), Seed, Id), Layout.GetLinkedBlocks(Id).Num() >= 2);
			}
			if (Block.Kind == ELevelRoomKind::SmallArena)
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: small arena is a dead end"), Seed), Layout.GetDoorsOf(Id).Num(), 1);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: small arena size"), Seed), Params.SmallArenaSize.Contains(Block.Cells.Num()));
			}
			if (Block.Kind == ELevelRoomKind::Normal)
			{
				Test.TestTrue(FString::Printf(TEXT("Seed %d: normal room size"), Seed), Params.NormalSize.Contains(Block.Cells.Num()));
			}
		}
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Test.TestTrue(FString::Printf(TEXT("Seed %d: door allowed (R4)"), Seed),
				LevelRooms::CanConnect(Layout.Blocks[Door.BlockA], Layout.Blocks[Door.BlockB], Door.Dir));
			Test.TestEqual(FString::Printf(TEXT("Seed %d: door between its blocks"), Seed), Layout.GetBlockAt(Door.GetOtherCell()), Door.BlockB);
		}
	}
}

namespace LevelRoomsZonesTest
{
	/** Stairs (R13): the lower cell's corridor neighbour lies opposite the upper cell's, so a ramp joins them; no doors on their faces. */
	void CheckStairs(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		const int32 Seed = Layout.Seed;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			if (!LevelCells::IsVertical(Door.Dir))
			{
				continue;
			}
			const FLevelCell Upper = Door.Dir == ELevelCellDir::Up ? Door.GetOtherCell() : Door.Cell;
			const FLevelCell Lower = Door.Dir == ELevelCellDir::Up ? Door.Cell : Door.GetOtherCell();
			const TArray<ELevelCellDir> UpperFaces = Layout.GetInnerFaces(Upper);
			const TArray<ELevelCellDir> LowerFaces = Layout.GetInnerFaces(Lower);
			if (Test.TestTrue(FString::Printf(TEXT("Seed %d: stair cells are corridor ends"), Seed), UpperFaces.Num() == 1 && LowerFaces.Num() == 1))
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: the ramp leads into the upper corridor"), Seed), UpperFaces[0], LevelCells::Opposite(LowerFaces[0]));
			}
			for (const FLevelDoor& Other : Layout.Doors)
			{
				const bool bTouches = Other.Cell == Upper || Other.Cell == Lower || Other.GetOtherCell() == Upper || Other.GetOtherCell() == Lower;
				Test.TestFalse(FString::Printf(TEXT("Seed %d: no doors on stair cells' faces"), Seed), bTouches && !LevelCells::IsVertical(Other.Dir));
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsArenaGatesTest, "TypicalShooter.LevelRooms.ArenaGates", LevelRoomsTest::Flags)
bool FLevelRoomsArenaGatesTest::RunTest(const FString& Parameters)
{
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Built = 0;
	int32 SmallArenas = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildPlan(Seed, Params, Layout))
		{
			continue;
		}
		++Built;
		SmallArenas += LevelRoomsTest::CountKind(Layout, ELevelRoomKind::SmallArena);
		LevelRoomsZonesTest::CheckArenaGates(*this, Layout, Params);
		LevelRoomsZonesTest::CheckBlocks(*this, Layout, Params);
	}
	AddInfo(FString::Printf(TEXT("%d of %d plans fit, %d small arenas"), Built, LevelRoomsTest::SeedCount, SmallArenas));
	TestTrue(TEXT("Most seeds fit"), Built * 4 >= LevelRoomsTest::SeedCount * 3);
	TestTrue(TEXT("Small arenas mostly fit"), SmallArenas * 4 >= Built * Params.SmallArenaCount * 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsLayersTest, "TypicalShooter.LevelRooms.Layers", LevelRoomsTest::Flags)
bool FLevelRoomsLayersTest::RunTest(const FString& Parameters)
{
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 WithStairs = 0;
	int32 Built = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildPlan(Seed, Params, Layout))
		{
			continue;
		}
		++Built;
		TSet<int32> Layers;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelCell& Cell : Block.Cells)
			{
				TestTrue(FString::Printf(TEXT("Seed %d: cell inside the layers"), Seed), Layout.Space.Contains(Cell));
				if (!Block.IsShaft() || Layout.GetElevatorCell(&Block - Layout.Blocks.GetData()) == Cell)
				{
					Layers.Add(Cell.Layer); // a shaft reaches the other layers only by its cab
				}
			}
		}
		LevelRoomsZonesTest::CheckStairs(*this, Layout);
		const bool bStairs = Algo::AnyOf(Layout.Doors, [](const FLevelDoor& Door) { return LevelCells::IsVertical(Door.Dir); });
		WithStairs += bStairs ? 1 : 0;
		TestEqual(FString::Printf(TEXT("Seed %d: more layers only through stairs"), Seed), Layers.Num() > 1, bStairs);
	}
	AddInfo(FString::Printf(TEXT("%d of %d plans use stairs"), WithStairs, Built));
	TestTrue(TEXT("Most plans use several layers"), WithStairs * 2 >= Built);

	FLevelRoomsParams Flat = Params;
	Flat.LayerCount = 1;
	Flat.Radius = 7;
	FLevelRoomLayout Layout;
	if (TestTrue(TEXT("One layer plan fits"), LevelRoomsTest::BuildPlan(3, Flat, Layout) || LevelRoomsTest::BuildPlan(4, Flat, Layout)))
	{
		TestFalse(TEXT("No stairs on one layer"), Algo::AnyOf(Layout.Doors, [](const FLevelDoor& Door) { return LevelCells::IsVertical(Door.Dir); }));
	}
	return true;
}

#endif

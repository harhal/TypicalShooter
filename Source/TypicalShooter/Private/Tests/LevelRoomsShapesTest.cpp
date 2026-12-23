// Tests for growing room and corridor shapes in free cells (LevelRooms R2, R3, R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"

namespace LevelRoomsShapesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelCellSpace MakeSpace()
	{
		FLevelCellSpace Space;
		Space.Radius = 4;
		Space.LayerCount = 3;
		return Space;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShapesTest, "TypicalShooter.LevelRooms.Shapes", LevelRoomsShapesTest::Flags)
bool FLevelRoomsShapesTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShapesTest;
	const FLevelCellSpace Space = MakeSpace();
	// The left half of layer 1 is taken.
	auto IsFree = [&Space](const FLevelCell& Cell) { return Space.Contains(Cell) && !(Cell.Layer == 1 && Cell.Hex.CellCoord.X < 0); };
	const FLevelCell Seed(1, 0, 1);

	for (int32 Seed32 = 1; Seed32 <= 30; ++Seed32)
	{
		FRandomStream Random(Seed32);
		const TArray<FLevelCell> Room = LevelRoomShapes::GrowRoom(Seed, 5, false, IsFree, Random);
		TestEqual(FString::Printf(TEXT("Seed %d: room reaches its size"), Seed32), Room.Num(), 5);
		TestTrue(FString::Printf(TEXT("Seed %d: room starts at the seed"), Seed32), Room.Contains(Seed));
		TestTrue(FString::Printf(TEXT("Seed %d: room is connected"), Seed32), LevelRoomShapes::IsConnected(Room));
		TestTrue(FString::Printf(TEXT("Seed %d: room uses free cells of one layer"), Seed32),
			Algo::AllOf(Room, [&IsFree](const FLevelCell& Cell) { return IsFree(Cell) && Cell.Layer == 1; }));

		const TArray<FLevelCell> Arena = LevelRoomShapes::GrowRoom(Seed, 10, true, IsFree, Random);
		TestEqual(FString::Printf(TEXT("Seed %d: arena reaches its size"), Seed32), Arena.Num(), 10);
		TestTrue(FString::Printf(TEXT("Seed %d: arena has a radius 1 core"), Seed32), LevelRoomShapes::HasFatCore(Arena));
		TestTrue(FString::Printf(TEXT("Seed %d: arena contains the seed"), Seed32), Arena.Contains(Seed));
		TestTrue(FString::Printf(TEXT("Seed %d: arena is free"), Seed32), Algo::AllOf(Arena, IsFree));

		const TArray<FLevelCell> Corridor = LevelRoomShapes::GrowCorridor(Seed, 4, IsFree, Random, 0.6f);
		TestEqual(FString::Printf(TEXT("Seed %d: corridor reaches its length"), Seed32), Corridor.Num(), 4);
		TestEqual(FString::Printf(TEXT("Seed %d: corridor starts at the seed"), Seed32), Corridor[0], Seed);
		TestTrue(FString::Printf(TEXT("Seed %d: corridor is a chain"), Seed32), LevelRoomShapes::IsChain(Corridor));
		TestTrue(FString::Printf(TEXT("Seed %d: corridor is free"), Seed32), Algo::AllOf(Corridor, IsFree));
	}

	FRandomStream Random(7);
	auto Strip = [](const FLevelCell& Cell) { return Cell.Layer == 0 && Cell.Hex.CellCoord.Y == 0; };
	TestTrue(TEXT("No radius 1 hex in a strip: no arena"), LevelRoomShapes::GrowRoom(FLevelCell(0, 0, 0), 8, true, Strip, Random).IsEmpty());
	auto OnlyTwo = [](const FLevelCell& Cell) { return Cell == FLevelCell(0, 0, 0) || Cell == FLevelCell(1, 0, 0); };
	TestEqual(TEXT("Room stops when the free space runs out"), LevelRoomShapes::GrowRoom(FLevelCell(0, 0, 0), 5, false, OnlyTwo, Random).Num(), 2);

	TestFalse(TEXT("A triangle is not a chain"), LevelRoomShapes::IsChain({FLevelCell(0, 0, 0), FLevelCell(1, 0, 0), FLevelCell(0, 1, 0)}));
	TestFalse(TEXT("Cells of two layers are not a chain"), LevelRoomShapes::IsChain({FLevelCell(0, 0, 0), FLevelCell(0, 0, 1)}));
	TestTrue(TEXT("A straight line is a chain"), LevelRoomShapes::IsChain({FLevelCell(0, 0, 0), FLevelCell(1, 0, 0), FLevelCell(2, 0, 0)}));
	return true;
}

#endif

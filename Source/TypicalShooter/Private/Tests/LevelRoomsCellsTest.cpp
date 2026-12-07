// Tests for layered level cells and the cell space (LevelRooms R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCell.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCellsTest, "TypicalShooter.LevelRooms.Cells",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsCellsTest::RunTest(const FString& Parameters)
{
	const FLevelCell Cell(1, -1, 1);
	TestEqual(TEXT("Up keeps the hex"), LevelCells::GetNeighbor(Cell, ELevelCellDir::Up), FLevelCell(1, -1, 2));
	TestEqual(TEXT("Down keeps the hex"), LevelCells::GetNeighbor(Cell, ELevelCellDir::Down), FLevelCell(1, -1, 0));
	TestEqual(TEXT("Faces keep the layer"), LevelCells::GetNeighbor(Cell, ELevelCellDir::Right),
		FLevelCell(HexFaces::GetNeighbor(Cell.Hex, EHexFace::Right), 1));
	TestEqual(TEXT("Six face neighbours"), LevelCells::GetFaceNeighbors(Cell).Num(), 6);

	for (int32 Index = 0; Index < LevelCells::NumDirs; ++Index)
	{
		const ELevelCellDir Dir = LevelCells::FromIndex(Index);
		const FLevelCell Neighbor = LevelCells::GetNeighbor(Cell, Dir);
		ELevelCellDir Found;
		TestTrue(FString::Printf(TEXT("Dir %d: found towards the neighbour"), Index), LevelCells::DirTowards(Cell, Neighbor, Found));
		TestEqual(FString::Printf(TEXT("Dir %d: same direction"), Index), Found, Dir);
		TestEqual(FString::Printf(TEXT("Dir %d: opposite leads back"), Index), LevelCells::GetNeighbor(Neighbor, LevelCells::Opposite(Dir)), Cell);
	}
	ELevelCellDir Unused;
	TestFalse(TEXT("Two layers apart is not adjacent"), LevelCells::DirTowards(Cell, FLevelCell(1, -1, 3), Unused));
	TestFalse(TEXT("Diagonal across layers is not adjacent"), LevelCells::DirTowards(Cell, FLevelCell(2, -1, 2), Unused));
	TestFalse(TEXT("A cell is not its own neighbour"), LevelCells::DirTowards(Cell, Cell, Unused));

	FLevelCellSpace Space;
	Space.Radius = 2;
	Space.LayerCount = 3;
	const TArray<FLevelCell> Cells = Space.GetCells();
	TestEqual(TEXT("19 cells per layer, 3 layers"), Cells.Num(), 57);
	TestEqual(TEXT("Layer by layer"), Cells[19].Layer, 1);
	TestTrue(TEXT("Contains the top layer"), Space.Contains(FLevelCell(0, 0, 2)));
	TestFalse(TEXT("No layer above the top"), Space.Contains(FLevelCell(0, 0, 3)));
	TestFalse(TEXT("No layer below the bottom"), Space.Contains(FLevelCell(0, 0, -1)));
	TestFalse(TEXT("Outside the radius"), Space.Contains(FLevelCell(3, 0, 0)));
	TestEqual(TEXT("Centre of the middle layer: 6 faces + up + down"), Space.GetNeighbors(FLevelCell(0, 0, 1)).Num(), 8);
	TestEqual(TEXT("Corner of the bottom layer: 3 faces + up"), Space.GetNeighbors(FLevelCell(2, 0, 0)).Num(), 4);
	return true;
}

#endif

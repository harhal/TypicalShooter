// Tests for the roles of room core cells: rotation keeps roles, old footprints become Solid cells (CoreEditor R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelCoresCellRolesTest
{
	const FLevelPlacedTileCell* Find(const TArray<FLevelPlacedTileCell>& Cells, const FLevelCell& Cell)
	{
		return Cells.FindByPredicate([&Cell](const FLevelPlacedTileCell& Placed) { return Placed.Cell == Cell; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresCellRolesTest, "TypicalShooter.LevelCores.CellRoles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelCoresCellRolesTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresCellRolesTest;
	const FLevelCell Anchor(2, 3, 1);

	ALevelCoreTileActor* Core = NewObject<ALevelCoreTileActor>();
	const TArray<FLevelPlacedTileCell> Lone = Core->GetPlacedCells(Anchor, 2);
	TestTrue(TEXT("No cells = the anchor alone, Solid"), Lone.Num() == 1 && Lone[0].Cell == Anchor && Lone[0].Role == ELevelTileCellRole::Solid);

	// Anchor = cover, right = free, top right = spawn point; the right one repeated with another role.
	Core->Cells = {
		{FHhAxialCoord(0, 0), ELevelTileCellRole::Cover},
		{FHhAxialCoord(1, 0), ELevelTileCellRole::Free},
		{FHhAxialCoord(1, -1), ELevelTileCellRole::SpawnPoint},
		{FHhAxialCoord(1, 0), ELevelTileCellRole::Solid},
	};
	const TArray<FLevelPlacedTileCell> Turned = Core->GetPlacedCells(Anchor, 1);
	TestEqual(TEXT("A repeated offset is placed once"), Turned.Num(), 3);
	const FLevelPlacedTileCell* Centre = Find(Turned, Anchor);
	const FLevelPlacedTileCell* Right = Find(Turned, FLevelCell(2, 4, 1));
	const FLevelPlacedTileCell* TopRight = Find(Turned, FLevelCell(3, 3, 1));
	TestTrue(TEXT("The anchor keeps its role"), Centre && Centre->Role == ELevelTileCellRole::Cover);
	TestTrue(TEXT("Right turns to bottom right, keeps its first role"), Right && Right->Role == ELevelTileCellRole::Free);
	TestTrue(TEXT("Top right turns to right, keeps its role"), TopRight && TopRight->Role == ELevelTileCellRole::SpawnPoint);
	TestTrue(TEXT("GetCells = the placed cells"), Core->GetCells(Anchor, 1).Num() == 3 && Core->GetCells(Anchor, 1).Contains(FLevelCell(3, 3, 1)));

	const TArray<FLevelTileCell> Cells = {{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid}, {FHhAxialCoord(0, 1), ELevelTileCellRole::Free}};
	TestTrue(TEXT("GetOffsets: offsets in order"), LevelTileCells::GetOffsets(Cells) == TArray<FHhAxialCoord>({FHhAxialCoord(0, 0), FHhAxialCoord(0, 1)}));
	return true;
}

#endif

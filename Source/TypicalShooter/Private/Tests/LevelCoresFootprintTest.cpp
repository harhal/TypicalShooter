// Tests for room core footprints: rotation and cells (LevelGenerationRules B1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelCoresTestFixture.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresFootprintTest, "TypicalShooter.LevelCores.Footprint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelCoresFootprintTest::RunTest(const FString& Parameters)
{
	// Rotation follows the face order, as face masks do.
	for (int32 Face = 0; Face < HexFaces::Num; ++Face)
	{
		for (int32 Steps = -7; Steps <= 7; ++Steps)
		{
			const FHhAxialCoord Expected = HexFaces::GetNeighborOffset(HexFaces::FromIndex(Face + Steps));
			const FHhAxialCoord Rotated = LevelCoreFootprint::Rotate(HexFaces::GetNeighborOffset(HexFaces::FromIndex(Face)), Steps);
			TestTrue(FString::Printf(TEXT("Face %d rotated by %d"), Face, Steps), Rotated == Expected);
		}
	}
	const FHhAxialCoord Far(2, -1);
	TestTrue(TEXT("Six steps bring a far offset back"), LevelCoreFootprint::Rotate(Far, 6) == Far);
	TestTrue(TEXT("Rotation keeps the hex distance"), LevelCoreFootprint::Rotate(Far, 1) == FHhAxialCoord(1, 1));

	const FLevelCell Anchor(2, 3, 1);
	const TArray<FLevelCell> Single = LevelCoreFootprint::GetCells({}, Anchor, 4);
	TestTrue(TEXT("An empty footprint is the anchor alone"), Single.Num() == 1 && Single[0] == Anchor);

	// A triangle: anchor, right, top right.
	const TArray<FHhAxialCoord> Triangle = {FHhAxialCoord(0, 0), FHhAxialCoord(1, 0), FHhAxialCoord(1, -1)};
	const TArray<FLevelCell> Turned = LevelCoreFootprint::GetCells(Triangle, Anchor, 1);
	TestEqual(TEXT("Triangle keeps three cells"), Turned.Num(), 3);
	TestTrue(TEXT("Anchor stays"), Turned.Contains(Anchor));
	TestTrue(TEXT("Right turns to bottom right"), Turned.Contains(FLevelCell(2, 4, 1)));
	TestTrue(TEXT("Top right turns to right"), Turned.Contains(FLevelCell(3, 3, 1)));
	TestTrue(TEXT("Rotated footprint stays connected"), LevelRoomShapes::IsConnected(Turned));

	ALevelCoreTileActor* Core = NewObject<ALevelCoreTileActor>();
	TestEqual(TEXT("A core tile has the Core role"), Core->TileRole, ELevelTileRole::Core);
	Core->Cells = LevelCoresTest::MakeSolid(Triangle);
	TestTrue(TEXT("Core cells = footprint cells"), Core->GetCells(Anchor, 1) == Turned);
	return true;
}

#endif

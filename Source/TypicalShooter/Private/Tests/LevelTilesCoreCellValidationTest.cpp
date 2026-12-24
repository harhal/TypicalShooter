// Checks of a room core's cell roles against its prefab (CoreEditor R3): SpawnPoint / RewardPoint cells need their point,
// points and slots on Free cells are warned about, slots off the core's cells are errors.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesCoreCellValidationTest
{
	FLevelRoomGeometry MakeGeometry()
	{
		FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
		Geometry.TileSize = 800.f;
		Geometry.LayerHeight = 600.f;
		return Geometry;
	}

	/** Centre of the floor of the cell at Offset, in the prefab's frame. */
	FVector At(const FLevelRoomGeometry& Geometry, const int32 Q, const int32 R)
	{
		return Geometry.GetCellLocation(FLevelCell(Q, R, 0)) - Geometry.GetCellLocation(FLevelCell(0, 0, 0)) + FVector(30.0, -20.0, 40.0);
	}

	int32 Count(const TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity)
	{
		return Issues.FilterByPredicate([Severity](const FLevelTileIssue& Issue) { return Issue.Severity == Severity; }).Num();
	}

	FLevelTileSlot MakeSlot(const FVector& Location)
	{
		FLevelTileSlot Slot;
		Slot.Transform = FTransform(Location);
		Slot.Kinds = 1;
		return Slot;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCoreCellValidationTest, "TypicalShooter.LevelTiles.CoreCellValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesCoreCellValidationTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesCoreCellValidationTest;
	using ESeverity = ELevelTileIssueSeverity;
	const FLevelRoomGeometry Geometry = MakeGeometry();

	for (int32 Q = -2; Q <= 2; ++Q)
	{
		for (int32 R = -2; R <= 2; ++R)
		{
			TestTrue(FString::Printf(TEXT("FindOffset finds (%d, %d)"), Q, R), LevelCoreFootprint::FindOffset(At(Geometry, Q, R), Geometry) == FHhAxialCoord(Q, R));
		}
	}

	ULevelCoreTile* Core = NewObject<ULevelCoreTile>();
	Core->Prefab = AActor::StaticClass();
	Core->Cells = {
		{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid},
		{FHhAxialCoord(1, 0), ELevelTileCellRole::SpawnPoint},
		{FHhAxialCoord(0, 1), ELevelTileCellRole::RewardPoint},
		{FHhAxialCoord(-1, 0), ELevelTileCellRole::Free},
	};
	FLevelTileMeasure Measure;
	Measure.Bounds = FBox(FVector(-300.0, -300.0, 0.0), FVector(300.0, 300.0, 100.0));
	Measure.bBlocksPawn = true;

	TestEqual(TEXT("Spawn and reward cells without points: two errors"), Count(LevelTileValidation::Check(*Core, &Measure, Geometry), ESeverity::Error), 2);
	Measure.Points.Spawns.Add(FTransform(At(Geometry, 1, 0)));
	Measure.Points.Rewards.Add(FTransform(At(Geometry, 0, 1)));
	TestEqual(TEXT("With their points: no issues"), LevelTileValidation::Check(*Core, &Measure, Geometry).Num(), 0);

	// A point may stand on a Solid cell (an offer on a counter), but a Free cell may go to another tile.
	Measure.Points.Rewards.Add(FTransform(At(Geometry, 0, 0)));
	TestEqual(TEXT("A reward point on a Solid cell is fine"), LevelTileValidation::Check(*Core, &Measure, Geometry).Num(), 0);
	Measure.Points.Spawns.Add(FTransform(At(Geometry, -1, 0)));
	TestEqual(TEXT("A spawn point on a Free cell: a warning"), Count(LevelTileValidation::Check(*Core, &Measure, Geometry), ESeverity::Warning), 1);
	Measure.Points.Spawns.Pop();

	Measure.Slots.Add(MakeSlot(At(Geometry, 0, 0)));
	TestEqual(TEXT("A slot on a core cell is fine"), LevelTileValidation::Check(*Core, &Measure, Geometry).Num(), 0);
	Measure.Slots.Add(MakeSlot(At(Geometry, -1, 0)));
	TestEqual(TEXT("A slot on a Free cell: a warning"), Count(LevelTileValidation::Check(*Core, &Measure, Geometry), ESeverity::Warning), 1);
	Measure.Slots.Pop();
	Measure.Slots.Add(MakeSlot(At(Geometry, 1, -1)));
	const TArray<FLevelTileIssue> Off = LevelTileValidation::Check(*Core, &Measure, Geometry);
	TestTrue(TEXT("A slot off the core's cells: an error naming its cell"), Off.ContainsByPredicate([](const FLevelTileIssue& Issue)
	{
		return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(TEXT("(1, -1)"));
	}));
	return true;
}

#endif

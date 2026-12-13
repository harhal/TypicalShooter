// Checks of room core tiles without a world (LevelGenerationRules B1, B6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesCoreValidationTest
{
	FLevelRoomGeometry MakeGeometry()
	{
		FLevelRoomGeometry Geometry;
		Geometry.TileSize = 800.f;
		Geometry.LayerHeight = 600.f;
		return Geometry;
	}

	/** Two cells: the anchor and its right neighbour. */
	ULevelCoreTile* MakeCore(const ELevelRoomKind Kind)
	{
		ULevelCoreTile* Core = NewObject<ULevelCoreTile>();
		Core->Prefab = AActor::StaticClass();
		Core->RoomKinds = {Kind};
		Core->Footprint = {FHhAxialCoord(0, 0), FHhAxialCoord(1, 0)};
		return Core;
	}

	/** A slab over both cells, 50 cm high. */
	FLevelTileMeasure Measure(const double MaxX = 1200.0)
	{
		FLevelTileMeasure Result;
		Result.Bounds = FBox(FVector(-400.0, -400.0, -40.0), FVector(MaxX, 400.0, 50.0));
		Result.bBlocksPawn = true;
		return Result;
	}

	int32 Count(const TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity)
	{
		return Issues.FilterByPredicate([Severity](const FLevelTileIssue& Issue) { return Issue.Severity == Severity; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCoreValidationTest, "TypicalShooter.LevelTiles.CoreValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesCoreValidationTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesCoreValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	using ESeverity = ELevelTileIssueSeverity;

	ULevelTile* Plain = NewObject<ULevelTile>();
	Plain->Role = ELevelTileRole::Core;
	Plain->Prefab = AActor::StaticClass();
	TestEqual(TEXT("The Core role on a plain tile is an error"), Count(LevelTileValidation::Check(*Plain, nullptr, Geometry), ESeverity::Error), 1);

	ULevelCoreTile* Hall = MakeCore(ELevelRoomKind::BigArena);
	FLevelTileMeasure Fine = Measure();
	TestEqual(TEXT("A slab over its footprint is fine"), LevelTileValidation::Check(*Hall, &Fine, Geometry).Num(), 0);
	const FBox Envelope = LevelTileEnvelope::GetFor(*Hall, Geometry);
	TestTrue(TEXT("The space covers both cells and a layer up"), Envelope.IsInside(FVector(1100.0, 0.0, 500.0)) && !Envelope.IsInside(FVector(1700.0, 0.0, 0.0)));
	FLevelTileMeasure TooLong = Measure(2000.0);
	TestEqual(TEXT("Geometry past the footprint is an error"), Count(LevelTileValidation::Check(*Hall, &TooLong, Geometry), ESeverity::Error), 1);
	TestEqual(TEXT("An arena core needs no spawn points (spawn tiles may give them)"), Count(LevelTileValidation::Check(*Hall, &Fine, Geometry), ESeverity::Error), 0);

	FLevelTileMeasure FarPoint = Measure();
	FarPoint.Points.Spawns.Add(FTransform(FVector(2400.0, 0.0, 0.0)));
	TestEqual(TEXT("A point out of the footprint is an error"), Count(LevelTileValidation::Check(*Hall, &FarPoint, Geometry), ESeverity::Error), 1);

	ULevelCoreTile* Detached = MakeCore(ELevelRoomKind::BigArena);
	Detached->Footprint = {FHhAxialCoord(0, 0), FHhAxialCoord(2, 0)};
	TestEqual(TEXT("A footprint in pieces is an error"), Count(LevelTileValidation::Check(*Detached, nullptr, Geometry), ESeverity::Error), 1);
	ULevelCoreTile* NoAnchor = MakeCore(ELevelRoomKind::BigArena);
	NoAnchor->Footprint = {FHhAxialCoord(1, 0), FHhAxialCoord(2, 0)};
	TestEqual(TEXT("A footprint without its anchor is an error"), Count(LevelTileValidation::Check(*NoAnchor, nullptr, Geometry), ESeverity::Error), 1);
	ULevelCoreTile* Twice = MakeCore(ELevelRoomKind::BigArena);
	Twice->Footprint.Add(FHhAxialCoord(1, 0));
	TestEqual(TEXT("A repeated cell is a warning"), Count(LevelTileValidation::Check(*Twice, nullptr, Geometry), ESeverity::Warning), 1);

	ULevelCoreTile* Counter = MakeCore(ELevelRoomKind::Shop);
	FLevelTileMeasure NoReward = Measure();
	TestEqual(TEXT("A shop core without a reward point is an error"), Count(LevelTileValidation::Check(*Counter, &NoReward, Geometry), ESeverity::Error), 1);
	FLevelTileMeasure WithReward = Measure();
	WithReward.Points.Rewards.Add(FTransform(FVector(800.0, 0.0, 50.0)));
	TestEqual(TEXT("With one it is fine"), LevelTileValidation::Check(*Counter, &WithReward, Geometry).Num(), 0);
	ULevelCoreTile* Pedestal = MakeCore(ELevelRoomKind::Secret);
	TestEqual(TEXT("So is a reward room core"), Count(LevelTileValidation::Check(*Pedestal, &NoReward, Geometry), ESeverity::Error), 1);

	// Point tiles apart from cores (B4a) need their point.
	ULevelTile* Hatch = NewObject<ULevelTile>();
	Hatch->Role = ELevelTileRole::SpawnPoint;
	Hatch->Prefab = AActor::StaticClass();
	FLevelTileMeasure Flat;
	Flat.Bounds = FBox(FVector(-200.0, -200.0, -5.0), FVector(200.0, 200.0, 10.0));
	TestEqual(TEXT("A spawn tile without a spawn point is an error"), Count(LevelTileValidation::Check(*Hatch, &Flat, Geometry), ESeverity::Error), 1);
	Flat.Points.Spawns.Add(FTransform(FVector(0.0, 0.0, 10.0)));
	TestEqual(TEXT("With one it is fine"), LevelTileValidation::Check(*Hatch, &Flat, Geometry).Num(), 0);
	ULevelTile* Podium = NewObject<ULevelTile>();
	Podium->Role = ELevelTileRole::RewardPoint;
	Podium->Prefab = AActor::StaticClass();
	TestEqual(TEXT("A reward tile without a reward point is an error"), Count(LevelTileValidation::Check(*Podium, &Flat, Geometry), ESeverity::Error), 1);

	ULevelCoreTile* InCorridor = MakeCore(ELevelRoomKind::Corridor);
	TestEqual(TEXT("Corridor kind is a warning"), Count(LevelTileValidation::Check(*InCorridor, nullptr, Geometry), ESeverity::Warning), 1);
	ULevelCoreTile* EmptyStyle = MakeCore(ELevelRoomKind::BigArena);
	EmptyStyle->Styles = {{NewObject<ULevelArenaStyle>(), 1.f}, {nullptr, 1.f}};
	TestEqual(TEXT("An empty style entry is a warning"), Count(LevelTileValidation::Check(*EmptyStyle, nullptr, Geometry), ESeverity::Warning), 1);
	return true;
}

#endif

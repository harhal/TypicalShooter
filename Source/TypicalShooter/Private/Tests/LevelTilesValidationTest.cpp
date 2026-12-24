// Tests for role envelopes and tile checks without a world (LevelTiles R5, R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelTileTestMake.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"

namespace LevelTilesValidationTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomGeometry MakeGeometry()
	{
		FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
		Geometry.TileSize = 800.f;
		Geometry.LayerHeight = 600.f;
		return Geometry;
	}

	double Circumradius(const FLevelRoomGeometry& Geometry) { return Geometry.TileSize / UE_SQRT_3; }

	/** The grey floor slab: the hex's box, 40 cm under the origin. */
	FBox GreyFloor(const FLevelRoomGeometry& Geometry)
	{
		return FBox(FVector(-Geometry.TileSize / 2.0, -Circumradius(Geometry), -40.0), FVector(Geometry.TileSize / 2.0, Circumradius(Geometry), 0.0));
	}

	FLevelTileMeasure Measure(const FBox& Bounds, const bool bBlocksPawn = true)
	{
		FLevelTileMeasure Result;
		Result.Bounds = Bounds;
		Result.bBlocksPawn = bBlocksPawn;
		return Result;
	}

	int32 Count(const TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity)
	{
		return Issues.FilterByPredicate([Severity](const FLevelTileIssue& Issue) { return Issue.Severity == Severity; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesEnvelopeFloorTest, "TypicalShooter.LevelTiles.EnvelopeFloor", LevelTilesValidationTest::Flags)
bool FLevelTilesEnvelopeFloorTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const FBox Floor = LevelTileEnvelope::Get(ELevelTileRole::Floor, Geometry);
	TestTrue(TEXT("Holds the grey floor"), Floor.IsInside(GreyFloor(Geometry)));
	TestFalse(TEXT("Not a floor with its origin in a corner"), Floor.IsInside(GreyFloor(Geometry).ShiftBy(FVector(Geometry.TileSize / 2.0, Circumradius(Geometry), 0.0))));
	TestFalse(TEXT("Not a floor in metres x 100"), Floor.IsInside(GreyFloor(Geometry).ExpandBy(Geometry.TileSize)));
	TestTrue(TEXT("Grate: as a floor"), LevelTileEnvelope::Get(ELevelTileRole::Floor, Geometry).IsInside(GreyFloor(Geometry)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesEnvelopeFacesTest, "TypicalShooter.LevelTiles.EnvelopeFaces", LevelTilesValidationTest::Flags)
bool FLevelTilesEnvelopeFacesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const double HalfFace = Circumradius(Geometry) / 2.0 + 20.0;
	const FBox GreyWall(FVector(-20.0, -HalfFace, 0.0), FVector(20.0, HalfFace, Geometry.LayerHeight));
	for (const ELevelTileRole Role : {ELevelTileRole::Wall, ELevelTileRole::Door, ELevelTileRole::Cover})
	{
		const FBox Envelope = LevelTileEnvelope::Get(Role, Geometry);
		TestTrue(FString::Printf(TEXT("Role %d holds the grey wall"), static_cast<int32>(Role)), Envelope.IsInside(GreyWall));
		TestFalse(FString::Printf(TEXT("Role %d: not two layers high"), static_cast<int32>(Role)),
			Envelope.IsInside(FBox(GreyWall.Min, GreyWall.Max + FVector(0.0, 0.0, Geometry.LayerHeight))));
	}
	// A chamfer prefab is as long as its kind's chamfer (ChamferKinds R5): the envelope of each fits its own and no longer.
	const double CornerHalf = LevelCorridorOutline::GetLength(ELevelChamferKind::Corner) * Circumradius(Geometry) / 2.0;
	const double HalfHalf = LevelCorridorOutline::GetLength(ELevelChamferKind::Half) * Circumradius(Geometry) / 2.0;
	const FBox GreyCorner(FVector(-20.0, -CornerHalf, 0.0), FVector(20.0, CornerHalf, Geometry.LayerHeight));
	const FBox GreyHalf(FVector(-20.0, -HalfHalf, 0.0), FVector(20.0, HalfHalf, Geometry.LayerHeight));
	TestTrue(TEXT("ChamferCorner holds a wall as long as the cut corner"), LevelTileEnvelope::Get(ELevelTileRole::ChamferCorner, Geometry).IsInside(GreyCorner));
	TestTrue(TEXT("ChamferHalf holds a wall as long as the half cut"), LevelTileEnvelope::Get(ELevelTileRole::ChamferHalf, Geometry).IsInside(GreyHalf));
	TestFalse(TEXT("ChamferHalf: not as long as a cut corner"), LevelTileEnvelope::Get(ELevelTileRole::ChamferHalf, Geometry).IsInside(GreyCorner));
	TestFalse(TEXT("ChamferCorner: not two layers high"),
		LevelTileEnvelope::Get(ELevelTileRole::ChamferCorner, Geometry).IsInside(FBox(GreyCorner.Min, GreyCorner.Max + FVector(0.0, 0.0, Geometry.LayerHeight))));
	const FBox LowSlab(FVector(0.0, -15.0, 0.0), FVector(Geometry.TileSize / 2.0, 15.0, 2.0));
	TestTrue(TEXT("Cover: holds a low slab from the centre to the face"), LevelTileEnvelope::Get(ELevelTileRole::Cover, Geometry).IsInside(LowSlab));
	TestFalse(TEXT("Cover: bounded in height"), LevelTileEnvelope::Get(ELevelTileRole::Cover, Geometry).IsInside(LowSlab.ExpandBy(FVector(0.0, 0.0, 300.0))));
	const FBox GreyRamp(FVector(-Geometry.TileSize / 2.0, -150.0, -40.0), FVector(Geometry.TileSize / 2.0, 150.0, Geometry.LayerHeight));
	TestTrue(TEXT("Ramp: across the cell, one layer up"), LevelTileEnvelope::Get(ELevelTileRole::Elevator, Geometry).IsInside(GreyRamp));
	const FBox ChamferNiche(FVector(-20.0, -80.0, 0.0), FVector(20.0, 80.0, 400.0));
	TestTrue(TEXT("Chamfer: a wider bevel fits too"), LevelTileEnvelope::Get(ELevelTileRole::ChamferCorner, Geometry).IsInside(ChamferNiche));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateGoodTest, "TypicalShooter.LevelTiles.ValidateGood", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateGoodTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const FLevelTileMeasure Floor = Measure(GreyFloor(Geometry));
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::Check(*LevelTileTest::MakeTile(ELevelTileRole::Floor), &Floor, Geometry);
	for (const FLevelTileIssue& Issue : Issues)
	{
		AddInfo(Issue.Message);
	}
	TestEqual(TEXT("A grey floor is fine"), Issues.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidatePrefabTest, "TypicalShooter.LevelTiles.ValidatePrefab", LevelTilesValidationTest::Flags)
bool FLevelTilesValidatePrefabTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const ALevelTileActor* Tile = LevelTileTest::MakeTile(ELevelTileRole::Wall);
	TestEqual(TEXT("Prefab not measured: no geometry checks"), LevelTileValidation::Check(*Tile, nullptr, Geometry).Num(), 0);
	const FLevelTileMeasure Empty = Measure(FBox(ForceInit));
	TestEqual(TEXT("Prefab without geometry: an error"), Count(LevelTileValidation::Check(*Tile, &Empty, Geometry), ELevelTileIssueSeverity::Error), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateExitTest, "TypicalShooter.LevelTiles.ValidateExit", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateExitTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const ALevelTileActor* Tile = LevelTileTest::MakeTile(ELevelTileRole::Exit, ALevelTileTestPiece::StaticClass());
	TestEqual(TEXT("An exit prefab must be an ALevelExit"), Count(LevelTileValidation::Check(*Tile, nullptr, Geometry), ELevelTileIssueSeverity::Error), 1);
	Tile = LevelTileTest::MakeTile(ELevelTileRole::Exit, ALevelExit::StaticClass());
	TestEqual(TEXT("ALevelExit is a valid exit prefab"), LevelTileValidation::Check(*Tile, nullptr, Geometry).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateDoorTest, "TypicalShooter.LevelTiles.ValidateDoor", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateDoorTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const ALevelTileActor* Tile = LevelTileTest::MakeTile(ELevelTileRole::Door, ALevelDoor::StaticClass());
	FLevelTileMeasure Leaf = Measure(FBox(FVector(-10.0, -100.0, 0.0), FVector(10.0, 100.0, 300.0)));
	auto HasFrameError = [&]()
	{
		return LevelTileValidation::Check(*Tile, &Leaf, Geometry).ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Message.Contains(TEXT("no frame")); });
	};
	TestTrue(TEXT("A leaf without a frame leaves holes in the wall (TileActor R18): an error"), HasFrameError());
	Leaf.bThemedPartBlocksPawn = true;
	TestFalse(TEXT("With a frame it is fine"), HasFrameError());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateGeometryTest, "TypicalShooter.LevelTiles.ValidateGeometry", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateGeometryTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const ALevelTileActor* Floor = LevelTileTest::MakeTile(ELevelTileRole::Floor);
	const FLevelTileMeasure Huge = Measure(GreyFloor(Geometry).ExpandBy(Geometry.TileSize));
	TestTrue(TEXT("Out of the envelope: an error"), Count(LevelTileValidation::Check(*Floor, &Huge, Geometry), ELevelTileIssueSeverity::Error) >= 1);
	const FLevelTileMeasure Raised = Measure(GreyFloor(Geometry).ShiftBy(FVector(0.0, 0.0, 40.0)));
	TestEqual(TEXT("Floor top above the origin: an error"), Count(LevelTileValidation::Check(*Floor, &Raised, Geometry), ELevelTileIssueSeverity::Error), 1);
	const FLevelTileMeasure Ghost = Measure(GreyFloor(Geometry), false);
	TestEqual(TEXT("Floor that does not block pawns: an error"), Count(LevelTileValidation::Check(*Floor, &Ghost, Geometry), ELevelTileIssueSeverity::Error), 1);
	const ALevelTileActor* Cover = LevelTileTest::MakeTile(ELevelTileRole::Cover);
	const FLevelTileMeasure LightCover = Measure(FBox(FVector(0.0, -15.0, 0.0), FVector(Geometry.TileSize / 2.0, 15.0, 2.0)), false);
	TestEqual(TEXT("A nonblocking cover can be decorative"), LevelTileValidation::Check(*Cover, &LightCover, Geometry).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateFiltersTest, "TypicalShooter.LevelTiles.ValidateFilters", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateFiltersTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const ALevelTileActor* Wall = LevelTileTest::MakeTile(ELevelTileRole::Wall);
	TestEqual(TEXT("Tile has no layer filter to validate"), LevelTileValidation::Check(*Wall, nullptr, Geometry).Num(), 0);
	const ALevelTileActor* Chamfer = LevelTileTest::MakeTile(ELevelTileRole::ChamferCorner);
	TestEqual(TEXT("Height on a chamfer: fine"), LevelTileValidation::Check(*Chamfer, nullptr, Geometry).Num(), 0);
	const ALevelTileActor* Stripe = LevelTileTest::MakeTile(ELevelTileRole::Cover);
	TestEqual(TEXT("Tile has no room-kind filter to validate"), LevelTileValidation::Check(*Stripe, nullptr, Geometry).Num(), 0);
	const ALevelTileActor* Floor = LevelTileTest::MakeTile(ELevelTileRole::Floor);
	TestEqual(TEXT("A floor for arenas: fine"), LevelTileValidation::Check(*Floor, nullptr, Geometry).Num(), 0);
	TestEqual(TEXT("Tile has no selection weight to validate"), LevelTileValidation::Check(*Floor, nullptr, Geometry).Num(), 0);
	return true;
}

#endif

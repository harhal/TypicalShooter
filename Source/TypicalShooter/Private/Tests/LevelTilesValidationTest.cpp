// Tests for role envelopes and tile checks without a world (LevelTiles R5, R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesValidationTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomGeometry MakeGeometry()
	{
		FLevelRoomGeometry Geometry;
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

	ULevelTile* MakeTile(const ELevelTileRole Role)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = AActor::StaticClass();
		return Tile;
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
	TestTrue(TEXT("Grate: as a floor"), LevelTileEnvelope::Get(ELevelTileRole::Grate, Geometry).IsInside(GreyFloor(Geometry)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesEnvelopeFacesTest, "TypicalShooter.LevelTiles.EnvelopeFaces", LevelTilesValidationTest::Flags)
bool FLevelTilesEnvelopeFacesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const double HalfFace = Circumradius(Geometry) / 2.0 + 20.0;
	const FBox GreyWall(FVector(-20.0, -HalfFace, 0.0), FVector(20.0, HalfFace, Geometry.LayerHeight));
	for (const ELevelTileRole Role : {ELevelTileRole::Wall, ELevelTileRole::Doorway, ELevelTileRole::Railing})
	{
		const FBox Envelope = LevelTileEnvelope::Get(Role, Geometry);
		TestTrue(FString::Printf(TEXT("Role %d holds the grey wall"), static_cast<int32>(Role)), Envelope.IsInside(GreyWall));
		TestFalse(FString::Printf(TEXT("Role %d: not two layers high"), static_cast<int32>(Role)),
			Envelope.IsInside(FBox(GreyWall.Min, GreyWall.Max + FVector(0.0, 0.0, Geometry.LayerHeight))));
		TestFalse(FString::Printf(TEXT("Role %d: not centred on the cell instead of the face"), static_cast<int32>(Role)),
			Envelope.IsInside(GreyWall.ShiftBy(FVector(-Geometry.TileSize / 2.0, 0.0, 0.0))));
	}
	const FBox GreyChamfer(FVector(-20.0, -50.0, 0.0), FVector(20.0, 50.0, Geometry.LayerHeight));
	TestTrue(TEXT("Chamfer holds a 100 cm wall"), LevelTileEnvelope::Get(ELevelTileRole::Chamfer, Geometry).IsInside(GreyChamfer));
	TestFalse(TEXT("Chamfer: not a whole face long"), LevelTileEnvelope::Get(ELevelTileRole::Chamfer, Geometry).IsInside(GreyWall));
	const FBox GreyStripe(FVector(0.0, -15.0, 0.0), FVector(Geometry.TileSize / 2.0, 15.0, 2.0));
	TestTrue(TEXT("Stripe: from the centre to the face"), LevelTileEnvelope::Get(ELevelTileRole::Stripe, Geometry).IsInside(GreyStripe));
	TestFalse(TEXT("Stripe: not standing up"), LevelTileEnvelope::Get(ELevelTileRole::Stripe, Geometry).IsInside(GreyStripe.ExpandBy(FVector(0.0, 0.0, 300.0))));
	const FBox GreyRamp(FVector(-Geometry.TileSize / 2.0, -150.0, -40.0), FVector(Geometry.TileSize / 2.0, 150.0, Geometry.LayerHeight));
	TestTrue(TEXT("Ramp: across the cell, one layer up"), LevelTileEnvelope::Get(ELevelTileRole::Ramp, Geometry).IsInside(GreyRamp));
	const FBox GreyNiche(FVector(-150.0, -110.0, 0.0), FVector(0.0, 110.0, 400.0));
	TestTrue(TEXT("Niche: behind its gap"), LevelTileEnvelope::Get(ELevelTileRole::Niche, Geometry).IsInside(GreyNiche));
	TestFalse(TEXT("Niche: not into the corridor"), LevelTileEnvelope::Get(ELevelTileRole::Niche, Geometry).IsInside(GreyNiche.ShiftBy(FVector(300.0, 0.0, 0.0))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateGoodTest, "TypicalShooter.LevelTiles.ValidateGood", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateGoodTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const FLevelTileMeasure Floor = Measure(GreyFloor(Geometry));
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::Check(*MakeTile(ELevelTileRole::Floor), &Floor, Geometry);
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
	ULevelTile* Tile = MakeTile(ELevelTileRole::Wall);
	Tile->Prefab.Reset();
	TestEqual(TEXT("No prefab: an error"), Count(LevelTileValidation::Check(*Tile, nullptr, Geometry), ELevelTileIssueSeverity::Error), 1);
	Tile->Prefab = AActor::StaticClass();
	TestEqual(TEXT("Prefab not measured: no geometry checks"), LevelTileValidation::Check(*Tile, nullptr, Geometry).Num(), 0);
	const FLevelTileMeasure Empty = Measure(FBox(ForceInit));
	TestEqual(TEXT("Prefab without geometry: an error"), Count(LevelTileValidation::Check(*Tile, &Empty, Geometry), ELevelTileIssueSeverity::Error), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateGeometryTest, "TypicalShooter.LevelTiles.ValidateGeometry", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateGeometryTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const ULevelTile* Floor = MakeTile(ELevelTileRole::Floor);
	const FLevelTileMeasure Huge = Measure(GreyFloor(Geometry).ExpandBy(Geometry.TileSize));
	TestTrue(TEXT("Out of the envelope: an error"), Count(LevelTileValidation::Check(*Floor, &Huge, Geometry), ELevelTileIssueSeverity::Error) >= 1);
	const FLevelTileMeasure Raised = Measure(GreyFloor(Geometry).ShiftBy(FVector(0.0, 0.0, 40.0)));
	TestEqual(TEXT("Floor top above the origin: an error"), Count(LevelTileValidation::Check(*Floor, &Raised, Geometry), ELevelTileIssueSeverity::Error), 1);
	const FLevelTileMeasure Ghost = Measure(GreyFloor(Geometry), false);
	TestEqual(TEXT("Floor that does not block pawns: an error"), Count(LevelTileValidation::Check(*Floor, &Ghost, Geometry), ELevelTileIssueSeverity::Error), 1);
	const ULevelTile* Stripe = MakeTile(ELevelTileRole::Stripe);
	const FLevelTileMeasure Decal = Measure(FBox(FVector(0.0, -15.0, 0.0), FVector(Geometry.TileSize / 2.0, 15.0, 2.0)), false);
	TestEqual(TEXT("A stripe need not block"), LevelTileValidation::Check(*Stripe, &Decal, Geometry).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateFiltersTest, "TypicalShooter.LevelTiles.ValidateFilters", LevelTilesValidationTest::Flags)
bool FLevelTilesValidateFiltersTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesValidationTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	ULevelTile* Wall = MakeTile(ELevelTileRole::Wall);
	Wall->Layers = 2;
	TestEqual(TEXT("Height on a wall: a warning"), Count(LevelTileValidation::Check(*Wall, nullptr, Geometry), ELevelTileIssueSeverity::Warning), 1);
	ULevelTile* Chamfer = MakeTile(ELevelTileRole::Chamfer);
	Chamfer->Layers = 2;
	TestEqual(TEXT("Height on a chamfer: fine"), LevelTileValidation::Check(*Chamfer, nullptr, Geometry).Num(), 0);
	ULevelTile* Stripe = MakeTile(ELevelTileRole::Stripe);
	Stripe->RoomKinds = {ELevelRoomKind::BigArena};
	TestEqual(TEXT("A stripe only off corridors: a warning"), Count(LevelTileValidation::Check(*Stripe, nullptr, Geometry), ELevelTileIssueSeverity::Warning), 1);
	ULevelTile* Floor = MakeTile(ELevelTileRole::Floor);
	Floor->RoomKinds = {ELevelRoomKind::BigArena};
	TestEqual(TEXT("A floor for arenas: fine"), LevelTileValidation::Check(*Floor, nullptr, Geometry).Num(), 0);
	Floor->Weight = 0.f;
	TestEqual(TEXT("Weight 0: a warning"), Count(LevelTileValidation::Check(*Floor, nullptr, Geometry), ELevelTileIssueSeverity::Warning), 1);
	return true;
}

#endif

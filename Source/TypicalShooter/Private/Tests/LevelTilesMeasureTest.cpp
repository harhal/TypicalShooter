// Tests for measuring tile prefabs in a world and checking tiles with them (LevelTiles R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyStripe.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Misc/DataValidation.h"

namespace LevelTilesMeasureTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* MakeTile(const ELevelTileRole Role, UClass* Prefab)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		return Tile;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesMeasurePrefabTest, "TypicalShooter.LevelTiles.MeasurePrefab", LevelTilesMeasureTest::Flags)
bool FLevelTilesMeasurePrefabTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const FLevelTileMeasure Stripe = LevelTileMeasure::Measure(*Fixture.World, *ALevelGreyStripe::StaticClass());
	TestTrue(TEXT("Stripe measured"), Stripe.Bounds.IsValid != 0);
	TestTrue(TEXT("Stripe runs from the origin to the face"), Stripe.Bounds.Min.Equals(FVector(0.0, -15.0, 0.0), 1.0)
		&& Stripe.Bounds.Max.Equals(FVector(Geometry.TileSize / 2.0, 15.0, 2.0), 1.0));
	TestFalse(TEXT("Stripe does not block"), Stripe.bBlocksPawn);

	const FLevelTileMeasure Railing = LevelTileMeasure::Measure(*Fixture.World, *ALevelRailing::StaticClass());
	TestTrue(TEXT("Railing blocks"), Railing.bBlocksPawn);
	TestTrue(TEXT("Railing stands on the origin"), FMath::IsNearlyZero(Railing.Bounds.Min.Z, 1.0) && Railing.Bounds.Max.Z > 50.0);
	int32 Left = 0;
	for (TActorIterator<AActor> It(Fixture.World); It; ++It)
	{
		Left += IsValid(*It) && (It->IsA<ALevelGreyStripe>() || It->IsA<ALevelRailing>()) ? 1 : 0;
	}
	TestEqual(TEXT("Measured actors are gone"), Left, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCheckInWorldTest, "TypicalShooter.LevelTiles.CheckInWorld", LevelTilesMeasureTest::Flags)
bool FLevelTilesCheckInWorldTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesMeasureTest;
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	TestEqual(TEXT("A grey stripe as a stripe: fine"),
		LevelTileValidation::CheckInWorld(*Fixture.World, *MakeTile(ELevelTileRole::Stripe, ALevelGreyStripe::StaticClass()), Geometry).Num(), 0);
	const TArray<FLevelTileIssue> AsFloor =
		LevelTileValidation::CheckInWorld(*Fixture.World, *MakeTile(ELevelTileRole::Floor, ALevelGreyStripe::StaticClass()), Geometry);
	TestTrue(TEXT("A stripe as a floor: players fall through"), AsFloor.ContainsByPredicate([](const FLevelTileIssue& Issue)
	{
		return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(TEXT("pawns"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesDataValidationTest, "TypicalShooter.LevelTiles.DataValidation", LevelTilesMeasureTest::Flags)
bool FLevelTilesDataValidationTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesMeasureTest;
	FDataValidationContext Good;
	TestEqual(TEXT("A fitting tile is valid"), MakeTile(ELevelTileRole::Stripe, ALevelGreyStripe::StaticClass())->IsDataValid(Good), EDataValidationResult::Valid);
	FDataValidationContext Bad;
	TestEqual(TEXT("A stripe as a floor is invalid"), MakeTile(ELevelTileRole::Floor, ALevelGreyStripe::StaticClass())->IsDataValid(Bad), EDataValidationResult::Invalid);
	TestTrue(TEXT("With the reason"), Bad.GetNumErrors() > 0);
	return true;
}

#endif

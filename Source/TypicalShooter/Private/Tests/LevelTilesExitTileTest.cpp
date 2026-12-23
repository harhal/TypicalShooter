// Exits come from the elevator style's Exit tiles (BiomeSettings T5): the builder spawns the tile's class; the biome check
// wants an Exit tile in the elevator style's set and none elsewhere.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "TileTestContent.h"
#include "LevelBiomeTestFixture.h"
#include "LevelTilesTestExit.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesExitTileTest
{
	int32 CountErrors(const TArray<FLevelTileIssue>& Issues)
	{
		return Issues.FilterByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }).Num();
	}

	int32 CountWarnings(const TArray<FLevelTileIssue>& Issues)
	{
		return Issues.FilterByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Warning; }).Num();
	}

	void RemoveExits(const ULevelRoomStyle& Style)
	{
		const_cast<ULevelTileSet&>(*Style.TileSet).Roles.RemoveAll([](const FLevelTileSetRole& Group) { return Group.Role == ELevelTileRole::Exit; });
	}

	/** Style's set becomes a copy of the old one with the test exit as its only Exit tile. */
	void AddExit(const ULevelRoomStyle& Style)
	{
		RemoveExits(Style);
		LevelBiomeTest::AddToStyle(Style, LevelBiomeTest::MakeTile(ELevelTileRole::Exit, TSoftClassPtr<AActor>(ALevelTilesTestExit::StaticClass())));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesExitTileBuiltTest, "TypicalShooter.LevelTiles.ExitTileBuilt", RunBuildTest::Flags)
bool FLevelTilesExitTileBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesExitTileTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	AddExit(LevelBiomeTest::GetElevatorStyle(*Biome));
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Seed = 3;
	Builder->FinishSpawning(FTransform::Identity);
	if (!TestFalse(TEXT("The level has exits"), Builder->GetExits().IsEmpty()))
	{
		return false;
	}
	for (const ALevelExit* Exit : Builder->GetExits())
	{
		TestTrue(TEXT("Every exit is the elevator style's Exit tile"), Exit && Exit->IsA<ALevelTilesTestExit>());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesBiomeExitTilesTest, "TypicalShooter.LevelTiles.BiomeExitTiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesBiomeExitTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesExitTileTest;
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	RemoveExits(LevelBiomeTest::GetElevatorStyle(*Biome));
	TestEqual(TEXT("An elevator style without an Exit tile is an error: no way out"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 1);
	AddExit(LevelBiomeTest::GetElevatorStyle(*Biome));
	TestEqual(TEXT("With one it is fine"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 0);
	TestEqual(TEXT("... no warnings either"), CountWarnings(LevelTileValidation::CheckBiome(*Biome)), 0);
	AddExit(LevelBiomeTest::GetShopStyle(*Biome));
	TestEqual(TEXT("An Exit tile outside the elevator style is a warning"), CountWarnings(LevelTileValidation::CheckBiome(*Biome)), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesExitEnvelopeTest, "TypicalShooter.LevelTiles.ExitEnvelope", RunBuildTest::Flags)
bool FLevelTilesExitEnvelopeTest::RunTest(const FString& Parameters)
{
	// An exit stands on its cell's floor with its sign, hologram and lamps: the cell up to a layer, not a wall face.
	ShootingTest::FWorldFixture Fixture;
	const ULevelTile* Exit = LevelBiomeTest::MakeTile(ELevelTileRole::Exit, TSoftClassPtr<AActor>(TileTestContent::GetPrefab(ELevelTileRole::Exit)));
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Fixture.World, *Exit, FLevelRoomGeometry::FromSettings());
	for (const FLevelTileIssue& Issue : Issues)
	{
		AddInfo(Issue.Message);
	}
	TestFalse(TEXT("The grey exit fits the Exit role's space"), Issues.ContainsByPredicate([](const FLevelTileIssue& Issue)
	{
		return Issue.Severity == ELevelTileIssueSeverity::Error;
	}));
	return true;
}

#endif

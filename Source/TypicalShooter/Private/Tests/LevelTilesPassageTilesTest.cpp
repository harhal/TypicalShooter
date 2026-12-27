// Doors and elevator cabs are tiles of a room style's set (BiomeSettings R13). Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelParamsTestDefaults.h"
#include "LevelTileTestActors.h"
#include "LevelTileTestMake.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesPassageTilesTest
{
	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome& Biome)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = &Biome;
		Builder->Seed = 7;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesDoorTilesTest, "TypicalShooter.LevelTiles.DoorTiles", RunBuildTest::Flags)
bool FLevelTilesDoorTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPassageTilesTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetArenaStyle(*Biome), ELevelTileRole::Door, ALevelTileTestDoor::StaticClass());
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetBossArenaStyle(*Biome), ELevelTileRole::Door, ALevelTileTestDoor::StaticClass());
	const ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	int32 ArenaDoors = 0;
	int32 OtherDoors = 0;
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		const FLevelDoor& Door = Layout.Doors[Index];
		const ALevelDoor* Actor = Builder->GetDoors()[Index];
		if (LevelCells::IsVertical(Door.Dir))
		{
			continue;
		}
		const bool bArena = Layout.Blocks[Door.BlockA].IsArena() || Layout.Blocks[Door.BlockB].IsArena();
		(bArena ? ArenaDoors : OtherDoors) += 1;
		if (TestNotNull(FString::Printf(TEXT("Door %d"), Index), Actor))
		{
			TestEqual(FString::Printf(TEXT("Door %d: an arena's set wins"), Index), Actor->IsA<ALevelTileTestDoor>(), bArena);
		}
	}
	TestTrue(TEXT("Doors of both kinds"), ArenaDoors > 0 && OtherDoors > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesShaftTilesTest, "TypicalShooter.LevelTiles.ShaftTiles", RunBuildTest::Flags)
bool FLevelTilesShaftTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPassageTilesTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetElevatorStyle(*Biome), ELevelTileRole::ElevatorCab, ALevelTileTestCab::StaticClass());
	const ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome);
	TestTrue(TEXT("The level has cabs"), Builder->GetElevatorCabs().Num() > 1);
	for (const ALevelElevatorCab* Cab : Builder->GetElevatorCabs())
	{
		TestTrue(TEXT("A cab is the elevator set's"), Cab && Cab->IsA<ALevelTileTestCab>());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesActorClassTest, "TypicalShooter.LevelTiles.ActorRolePrefabs", RunBuildTest::Flags)
bool FLevelTilesActorClassTest::RunTest(const FString& Parameters)
{
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	ShootingTest::FWorldFixture Fixture(true);
	for (const ELevelTileRole Role : {ELevelTileRole::Cover, ELevelTileRole::Pillar, ELevelTileRole::Exit, ELevelTileRole::Door,
		ELevelTileRole::ElevatorCab})
	{
		const FString Name = StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role));
		const ALevelTileActor* Wrong = LevelTileTest::MakeTile(Role, ALevelTileTestSpawnHatch::StaticClass());
		TestTrue(Name + TEXT(": another actor's prefab is an error"), LevelTileValidation::Check(*Wrong, nullptr, Geometry).ContainsByPredicate(
			[](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(TEXT("must be a")); }));
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckInWorld(*Fixture.World, LevelBiomeTest::GetPlainPrefab(Role).LoadSynchronous(), Geometry))
		{
			AddError(Name + TEXT(": ") + Issue.Message);
		}
	}
	return true;
}

#endif

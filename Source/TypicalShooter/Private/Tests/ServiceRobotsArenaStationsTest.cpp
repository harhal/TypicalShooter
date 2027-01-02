// The game's encounters (ServiceRobots R6, R12): an arena a scavenger comes to has a station for its cargo, and his number is limited.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingStationType.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/LevelStationTestContent.h"
#include "Tests/ShootingTestFixture.h"

namespace ServiceRobotsArenaStationsTest
{
	TArray<const ULevelEncounter*> LoadEncounters()
	{
		TArray<FAssetData> Assets;
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		Registry.ScanPathsSynchronous({TEXT("/Game/Levels/Encounters")});
		Registry.GetAssetsByClass(ULevelEncounter::StaticClass()->GetClassPathName(), Assets);
		TArray<const ULevelEncounter*> Encounters;
		for (const FAssetData& Asset : Assets)
		{
			Encounters.Add(CastChecked<ULevelEncounter>(Asset.GetAsset()));
		}
		return Encounters;
	}

	bool TakesCargoOf(const URecyclingStationType* Station, const AEnemyCharacter& Robot)
	{
		const UCargoComponent* Cargo = Robot.FindComponentByClass<UCargoComponent>();
		return Station && Cargo && Station->BayShape == Cargo->BayShape;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotsArenaStationsTest, "TypicalShooter.ServiceRobots.Scavenger.Station.OnItsArenas", ShootingTest::Flags)
bool FServiceRobotsArenaStationsTest::RunTest(const FString& Parameters)
{
	using namespace ServiceRobotsArenaStationsTest;
	const TSubclassOf<AEnemyCharacter> Scavenger = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger);
	if (!TestNotNull(TEXT("BP_Enemy_Scavenger"), Scavenger.Get()))
	{
		return false;
	}
	int32 Found = 0;
	for (const ULevelEncounter* Encounter : LoadEncounters())
	{
		const FLevelEncounterEnemy* Entry = Encounter->Enemies.FindByPredicate([&Scavenger](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass == Scavenger; });
		if (Entry)
		{
			++Found;
			TestTrue(Encounter->GetName() + TEXT(": a limit of scavengers"), Entry->MaxAlive > 0);
			TestTrue(Encounter->GetName() + TEXT(": a station for its cargo"), Encounter->Stations.ContainsByPredicate([&Scavenger](const URecyclingStationType* Station)
			{
				return TakesCargoOf(Station, *Scavenger.GetDefaultObject());
			}));
		}
	}
	TestTrue(TEXT("Scavengers come to some arenas"), Found > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotsStationBiomesTest, "TypicalShooter.ServiceRobots.Scavenger.Station.InEveryBiome", ShootingTest::Flags)
bool FServiceRobotsStationBiomesTest::RunTest(const FString& Parameters)
{
	const URunDefinition* Run = RunContentTest::LoadRun();
	for (const ULevelBiome* Biome : Run ? RunContentTest::GetBiomes(*Run) : TArray<const ULevelBiome*>())
	{
		TArray<FLevelTileIssue> Issues;
		LevelStationValidation::CheckBiome(*Biome, Issues);
		for (const FLevelTileIssue& Issue : Issues)
		{
			AddError(Biome->GetName() + TEXT(": ") + Issue.Message);
		}
	}
	return TestNotNull(TEXT("DA_Run_Default"), Run);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotsStationChamferTest, "TypicalShooter.ServiceRobots.Scavenger.Station.InItsChamfer", ShootingTest::Flags)
bool FServiceRobotsStationChamferTest::RunTest(const FString& Parameters)
{
	using namespace LevelStationTestContent;
	const ShootingTest::FWorldFixture Fixture(true);
	const TArray<UClass*> Chamfers = GetChamfers();
	const TArray<UClass*> Stations = RunContentTest::GetSlotPrefabs(ELevelSlotKind::Station);
	TestTrue(TEXT("Chamfers and stations to put in them"), Chamfers.Num() > 1 && !Stations.IsEmpty());
	for (UClass* Chamfer : Chamfers)
	{
		for (UClass* Class : Stations)
		{
			const FPlaced Placed = Place(*Fixture.World, Chamfer, Class);
			const FString What = Chamfer->GetName() + TEXT(" with ") + Class->GetName();
			TestTrue(What + TEXT(": nothing of the station sticks out into the corridor"), Placed.GetFront() <= GetWallFace());
			TestTrue(What + TEXT(": nor through the walls behind the chamfer"), Placed.IsBehindWalls());
			TestTrue(What + TEXT(": its robot gets in"), Placed.IsWayFree(Fixture.World));
			TestTrue(What + TEXT(": a player reaches the tray"), Placed.IsTraySeen(Fixture.World));
			Placed.Destroy();
		}
	}
	return true;
}

#endif

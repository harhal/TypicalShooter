// The game's encounters (ServiceRobots R6, R12): an arena a scavenger comes to has a station for its cargo, and his number is limited.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingStation.h"
#include "Recycling/RecyclingStationType.h"
#include "Tests/EnemyTypesTestContent.h"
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

	bool TakesCargoOf(const TSubclassOf<AActor>& Station, const AEnemyCharacter& Robot)
	{
		const ARecyclingStation* Recycling = Station ? Cast<ARecyclingStation>(Station.GetDefaultObject()) : nullptr;
		const UCargoComponent* Cargo = Robot.FindComponentByClass<UCargoComponent>();
		return Recycling && Recycling->Type && Cargo && Recycling->Type->BayShape == Cargo->BayShape;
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
			TestTrue(Encounter->GetName() + TEXT(": a station for its cargo"), Encounter->Stations.ContainsByPredicate([&Scavenger](const TSubclassOf<AActor>& Station)
			{
				return TakesCargoOf(Station, *Scavenger.GetDefaultObject());
			}));
		}
	}
	TestTrue(TEXT("Scavengers come to some arenas"), Found > 0);
	return true;
}

#endif

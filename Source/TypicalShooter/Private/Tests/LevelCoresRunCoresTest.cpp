// The room cores of the run (LevelGenerationRules B1, CoreEditor; edited by hand): every core a style of DA_Run_Default
// takes passes its tile's validation (footprint, space, points, slots) and has reward points; puzzle trigger slots stand
// exactly on cores that arenas take.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Tests/RunContentTestFixture.h"

namespace LevelCoresRunCoresTest
{
	/** Cores of the run's styles → whether an arena takes them. */
	TMap<const ULevelCoreTile*, bool> GatherCores(const URunDefinition& Run)
	{
		TMap<const ULevelCoreTile*, bool> Cores;
		for (const bool bFinale : {false, true})
		{
			for (const ULevelBiome* Biome : RunContentTest::GetBiomes(Run, bFinale))
			{
				for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(*Biome))
				{
					for (const ULevelTile* Tile : Style->TileSet ? Style->TileSet->GetTiles() : TArray<TObjectPtr<const ULevelTile>>())
					{
						if (const ULevelCoreTile* Core = Cast<ULevelCoreTile>(Tile))
						{
							Cores.FindOrAdd(Core) |= Style->IsA<ULevelArenaStyle>();
						}
					}
				}
			}
		}
		return Cores;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresRunCoresTest, "TypicalShooter.LevelCores.RunCores",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelCoresRunCoresTest::RunTest(const FString& Parameters)
{
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const TMap<const ULevelCoreTile*, bool> Cores = LevelCoresRunCoresTest::GatherCores(*Run);
	TestFalse(TEXT("The run's styles take cores"), Cores.IsEmpty());
	for (const TPair<const ULevelCoreTile*, bool>& Pair : Cores)
	{
		const ULevelCoreTile& Core = *Pair.Key;
		const FString What = Core.GetName();
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckInWorld(*Fixture.World, Core, Geometry))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *What, *Issue.Message));
		}
		const UClass* Prefab = Core.Prefab.LoadSynchronous();
		if (!TestNotNull(What + TEXT(": prefab"), Prefab))
		{
			continue;
		}
		TestTrue(What + TEXT(": reward points"), !LevelTilePoints::Collect(Prefab).Rewards.IsEmpty());
		TestEqual(What + TEXT(": trigger slots exactly on arena cores"), !LevelSlots::Collect(Prefab).IsEmpty(), Pair.Value);
	}
	return true;
}

#endif

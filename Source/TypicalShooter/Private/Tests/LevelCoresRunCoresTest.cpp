// The room cores of the run (LevelGenerationRules B1, CoreEditor; edited by hand): every core a style of DA_Run_Default
// takes passes the validation of a tile (footprint, space, points, slots) and has reward points; puzzle trigger slots stand
// exactly on cores that arenas take.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Tests/RunContentTestFixture.h"

namespace LevelCoresRunCoresTest
{
	/** Cores of the run's styles → whether an arena takes them. */
	TMap<const ALevelCoreTileActor*, bool> GatherCores(const URunDefinition& Run)
	{
		TMap<const ALevelCoreTileActor*, bool> Cores;
		for (const bool bFinale : {false, true})
		{
			for (const ULevelBiome* Biome : RunContentTest::GetBiomes(Run, bFinale))
			{
				for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(*Biome))
				{
					const FLevelTileSetRole* Group = Style->TileSet ? Style->TileSet->FindRole(ELevelTileRole::Core) : nullptr;
					for (const FLevelTileSetEntry& Entry : Group ? Group->Entries : TArray<FLevelTileSetEntry>())
					{
						if (const ALevelCoreTileActor* Core = Cast<ALevelCoreTileActor>(Entry.LoadTile()))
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
	const TMap<const ALevelCoreTileActor*, bool> Cores = LevelCoresRunCoresTest::GatherCores(*Run);
	TestFalse(TEXT("The run's styles take cores"), Cores.IsEmpty());
	for (const TPair<const ALevelCoreTileActor*, bool>& Pair : Cores)
	{
		const ALevelCoreTileActor& Core = *Pair.Key;
		const UClass* Class = Core.GetClass();
		const FString What = Class->GetName();
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckInWorld(*Fixture.World, Core.GetClass(), Geometry))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *What, *Issue.Message));
		}
		TestTrue(What + TEXT(": reward points"), !LevelTilePoints::Collect(Class).Rewards.IsEmpty());
		TestEqual(What + TEXT(": trigger slots exactly on arena cores"), !LevelSlots::Collect(Class).IsEmpty(), Pair.Value);
	}
	return true;
}

#endif

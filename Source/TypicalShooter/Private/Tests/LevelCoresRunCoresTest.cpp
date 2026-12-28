// The room cores of the run (LevelGenerationRules B1, CoreEditor; edited by hand): every core a style of DA_Run_Default
// takes passes the validation of a tile (footprint, space, points, slots) and has reward points; puzzle trigger slots stand
// exactly on cores that arenas with puzzles take; a boss arena has none (BossArena R6), so its cores are free to have them or not.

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
	/** Who takes a core. */
	struct FTakers
	{
		bool bPuzzleArena = false;
		bool bBossArena = false;
	};

	/** Cores of the run's styles and who takes them. */
	TMap<const ALevelCoreTileActor*, FTakers> GatherCores(const URunDefinition& Run)
	{
		TMap<const ALevelCoreTileActor*, FTakers> Cores;
		for (const ULevelBiome* Biome : RunContentTest::GetBiomes(Run))
		{
			for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(*Biome))
			{
				const FLevelTileSetRole* Group = Style->TileSet ? Style->TileSet->FindRole(ELevelTileRole::Core) : nullptr;
				for (const FLevelTileSetEntry& Entry : Group ? Group->Entries : TArray<FLevelTileSetEntry>())
				{
					if (const ALevelCoreTileActor* Core = Cast<ALevelCoreTileActor>(Entry.LoadTile()))
					{
						FTakers& Takers = Cores.FindOrAdd(Core);
						const bool bBoss = Style->IsA<ULevelBossArenaStyle>();
						Takers.bBossArena |= bBoss;
						Takers.bPuzzleArena |= !bBoss && Style->IsA<ULevelArenaStyle>();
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
	const TMap<const ALevelCoreTileActor*, LevelCoresRunCoresTest::FTakers> Cores = LevelCoresRunCoresTest::GatherCores(*Run);
	TestFalse(TEXT("The run's styles take cores"), Cores.IsEmpty());
	for (const TPair<const ALevelCoreTileActor*, LevelCoresRunCoresTest::FTakers>& Pair : Cores)
	{
		const ALevelCoreTileActor& Core = *Pair.Key;
		const UClass* Class = Core.GetClass();
		const FString What = Class->GetName();
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckInWorld(*Fixture.World, Core.GetClass(), Geometry))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *What, *Issue.Message));
		}
		TestTrue(What + TEXT(": reward points"), !LevelTilePoints::Collect(Class).Rewards.IsEmpty());
		if (Pair.Value.bPuzzleArena || !Pair.Value.bBossArena)
		{
			TestEqual(What + TEXT(": trigger slots exactly on the cores of arenas with puzzles"), !LevelSlots::Collect(Class).IsEmpty(), Pair.Value.bPuzzleArena);
		}
	}
	return true;
}

#endif

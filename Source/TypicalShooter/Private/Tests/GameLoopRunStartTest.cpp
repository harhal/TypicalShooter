// Tests for the run's start from the lobby (GameLoop R9, R10): the run seed in the travel URL, the first level's biome.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/LevelBiome.h"
#include "Run/BiomeContent.h"
#include "Run/RunBiomeCatalogue.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"
#include "Run/RunTravel.h"

namespace GameLoopRunStartTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* RunPath = TEXT("/Game/Levels/Runs/Common/Common/Common/DA_Run_Default.DA_Run_Default");

	TSet<FString> GetTierOneBiomePackages()
	{
		TSet<FString> Result;
		for (const RunBiomeCatalogue::FBiome& Biome : RunBiomeCatalogue::GetBiomes())
		{
			if (Biome.Tier == 1)
			{
				Result.Add(BiomeContent::GetBiomePath(Biome));
			}
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRunSeedFromOptionsTest, "TypicalShooter.GameLoop.Run.SeedFromOptions",
	GameLoopRunStartTest::Flags)
bool FGameLoopRunSeedFromOptionsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Seed option"), RunTravel::ParseRunSeed(TEXT("?RunSeed=42")), 42);
	TestEqual(TEXT("Among other options"), RunTravel::ParseRunSeed(TEXT("?listen?RunSeed=7?Name=A")), 7);
	TestEqual(TEXT("No option"), RunTravel::ParseRunSeed(TEXT("?listen")), 0);
	TestEqual(TEXT("Empty"), RunTravel::ParseRunSeed(FString()), 0);
	TestEqual(TEXT("Not a number"), RunTravel::ParseRunSeed(TEXT("?RunSeed=abc")), 0);
	TestEqual(TEXT("Not positive"), RunTravel::ParseRunSeed(TEXT("?RunSeed=-5")), 0);

	const FString URL = RunTravel::MakeRunURL(TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms"), 123456);
	TestTrue(TEXT("URL starts with the map"), URL.StartsWith(TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms?")));
	TestEqual(TEXT("URL round trip"), RunTravel::ParseRunSeed(URL.Mid(URL.Find(TEXT("?")))), 123456);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopFirstLevelTierOneTest, "TypicalShooter.GameLoop.Run.FirstLevelTierOne",
	GameLoopRunStartTest::Flags)
bool FGameLoopFirstLevelTierOneTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRunStartTest;
	const URunDefinition* Run = LoadObject<URunDefinition>(nullptr, RunPath);
	if (!TestNotNull(TEXT("DA_Run_Default"), Run) || !TestFalse(TEXT("Run has levels"), Run->Levels.IsEmpty()))
	{
		return false;
	}
	TSet<FString> Seen;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		const ULevelBiome* Biome = RunLevels::PickFirstBiome(Run->Levels[0], Seed);
		Seen.Add(Biome ? Biome->GetPackage()->GetName() : FString(TEXT("<none>")));
	}
	const TSet<FString> Expected = GetTierOneBiomePackages();
	TestEqual(TEXT("Four tier one biomes"), Expected.Num(), 4);
	TestTrue(TEXT("Only tier one biomes start a run"), Seen.Difference(Expected).IsEmpty());
	TestTrue(TEXT("Every tier one biome can start a run"), Expected.Difference(Seen).IsEmpty());
	TestEqual(TEXT("Same seed, same biome"), RunLevels::PickFirstBiome(Run->Levels[0], 99), RunLevels::PickFirstBiome(Run->Levels[0], 99));
	return true;
}

#endif

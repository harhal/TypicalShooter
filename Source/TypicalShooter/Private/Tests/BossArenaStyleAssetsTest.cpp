// Content test of the run's boss arenas (BossArena R6; edited by hand): every biome has a boss arena of its own.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/RunContentTestFixture.h"

namespace BossArenaStyleAssetsTest
{
	/** Its scope without the room: "<Tier>/<Biome>". */
	FString GetBiomeFolder(const UObject* Object)
	{
		return FPaths::GetPath(RunContentTest::GetScope(Object));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaStyleAssetsTest, "TypicalShooter.BossArena.StyleAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBossArenaStyleAssetsTest::RunTest(const FString& Parameters)
{
	using namespace BossArenaStyleAssetsTest;
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	for (const bool bFinale : {false, true})
	{
		for (const ULevelBiome* Biome : RunContentTest::GetBiomes(*Run, bFinale))
		{
			const FString What = Biome->GetName();
			const ULevelBossArenaStyle* Style = Biome->Rooms.BossArenaStyle;
			if (TestNotNull(What + TEXT(": a boss arena style"), Style))
			{
				TestEqual(What + TEXT(": the boss arena is the biome's own"), GetBiomeFolder(Style), GetBiomeFolder(Biome));
			}
		}
	}
	return true;
}

#endif

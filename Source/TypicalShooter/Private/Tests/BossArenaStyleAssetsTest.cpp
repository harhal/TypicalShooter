// Content test of the run's boss arenas (BossArena R6; edited by hand): every biome has a boss arena of its own, and the
// biomes of one tier share the tier's asset with their boss.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/RunContentTestFixture.h"

namespace BossArenaStyleAssetsTest
{
	/** The tier folder of an asset (the first part of its scope). */
	FString GetTierFolder(const UObject* Object)
	{
		FString Tier;
		return RunContentTest::GetScope(Object).Split(TEXT("/"), &Tier, nullptr) ? Tier : FString();
	}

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
	TMap<FString, const ULevelTier*> Tiers;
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
			if (TestNotNull(What + TEXT(": a tier"), Biome->Tier.Get()))
			{
				TestFalse(What + TEXT(": the tier's boss"), Biome->Tier->BossClass.IsNull());
				TestEqual(What + TEXT(": of its tier's folder"), GetTierFolder(Biome->Tier), GetTierFolder(Biome));
				TestTrue(What + TEXT(": one tier asset per tier"), Tiers.FindOrAdd(GetTierFolder(Biome), Biome->Tier) == Biome->Tier);
			}
		}
	}
	return true;
}

#endif

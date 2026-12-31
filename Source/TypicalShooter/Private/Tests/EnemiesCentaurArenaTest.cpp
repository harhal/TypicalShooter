// Tests of the arenas made for the centaur (BossCentaur R28, R29): data validation finds a core without the pillars or the straight runs
// a style asks for; every biome of the run's first level has a core of its own that passes and gives out the boss's reward.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/LevelRewardContainers.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelBossCoreValidation.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Tests/ArenaCoresTestFixture.h"
#include "Tests/LevelBiomeTestFixture.h"
#include "Tests/RunContentTestFixture.h"
#include "Tests/ShootingTestFixture.h"

namespace EnemiesCentaurArenaTest
{
	/** Errors of the style's data validation with Text in them. */
	int32 CountErrors(const ULevelBossArenaStyle& Style, const TCHAR* Text)
	{
		int32 Errors = 0;
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckStyle(Style))
		{
			Errors += Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(Text) ? 1 : 0;
		}
		return Errors;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurArenaValidationTest, "TypicalShooter.Enemies.Centaur.Arena.Validation", ShootingTest::Flags)
bool FEnemiesCentaurArenaValidationTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurArenaTest;
	// Three pillars around the middle leave only the sides of the hex.
	const FLevelArenaCoreOption Core = ArenaCoresTest::MakeHexCore(2);
	TestEqual(TEXT("Its pillars"), LevelBossCoreValidation::CountPillars(Core), 3);
	TestEqual(TEXT("Rows of three every way"), LevelBossCoreValidation::CountRunDirections(Core, 3), 3);
	TestEqual(TEXT("No row through the middle"), LevelBossCoreValidation::CountRunDirections(Core, 5), 0);

	// The fixture's core: 19 free cells, rows of five.
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	ULevelBossArenaStyle& Style = LevelBiomeTest::GetBossArenaStyle(*Biome);
	Style.MinRunCells = 5;
	Style.MinRunDirections = 3;
	TestEqual(TEXT("Long enough"), CountErrors(Style, TEXT("straight runs")), 0);
	TestEqual(TEXT("No pillars asked for"), CountErrors(Style, TEXT("pillars")), 0);
	Style.MinRunCells = 6;
	Style.MinPillars = 1;
	TestEqual(TEXT("Too short: an error"), CountErrors(Style, TEXT("straight runs")), 1);
	TestEqual(TEXT("No pillar: an error"), CountErrors(Style, TEXT("pillars")), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurArenaTierOneTest, "TypicalShooter.Enemies.Centaur.Arena.TierOne", ShootingTest::Flags)
bool FEnemiesCentaurArenaTierOneTest::RunTest(const FString& Parameters)
{
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestTrue(TEXT("The run has a first level"), Run && !Run->Levels.IsEmpty()))
	{
		return false;
	}
	TSet<const UClass*> Seen;
	for (const FRunBiomeEntry& Entry : Run->Levels[0].Biomes)
	{
		const ULevelBossArenaStyle* Style = Entry.Biome ? Entry.Biome->Rooms.BossArenaStyle.Get() : nullptr;
		if (!TestNotNull(TEXT("A boss arena style"), Style))
		{
			continue;
		}
		const FString What = Style->GetName();
		TestTrue(What + TEXT(": asks for three pillars or more"), Style->MinPillars >= 3);
		TestTrue(What + TEXT(": asks for runs in several directions"), Style->MinRunCells > 1 && Style->MinRunDirections > 1);
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckStyle(*Style))
		{
			TestTrue(What + TEXT(": ") + Issue.Message, Issue.Severity != ELevelTileIssueSeverity::Error);
		}
		const ULevelRewardContainers* Containers = Entry.Biome->RewardContainers;
		TestTrue(What + TEXT(": the reward of the beaten boss has a container"),
			Containers && !Containers->PickContainer(ELevelRewardPlace::Boss, 1).IsNull());
		TArray<UClass*> Cores;
		RunContentTest::AddPrefabs(Style->TileSet, ELevelTileRole::Core, Cores);
		TestFalse(What + TEXT(": has a core"), Cores.IsEmpty());
		for (const UClass* Core : Cores)
		{
			bool bShared = false;
			Seen.Add(Core, &bShared);
			TestFalse(FString::Printf(TEXT("%s: %s is its own"), *What, *Core->GetName()), bShared);
			TestEqual(What + TEXT(": the core lies in its folder"), RunContentTest::GetScope(Core), RunContentTest::GetScope(Style));
			int32 Rewards = 0;
			AActor::ForEachComponentOfActorClassDefault<ULevelRewardPointComponent>(TSubclassOf<AActor>(const_cast<UClass*>(Core)), [&Rewards](const ULevelRewardPointComponent*)
			{
				++Rewards;
				return true;
			});
			TestTrue(What + TEXT(": a place for the reward"), Rewards > 0);
		}
	}
	return true;
}

#endif

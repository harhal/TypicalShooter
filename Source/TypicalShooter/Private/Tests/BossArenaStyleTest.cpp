// Tests for the boss arena's style and boss (BossArena R6): the biome's own style gives the plan its size and height and the
// room its looks, the boss comes from the biome's tier; a biome without either is an error.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelBiomeTestFixture.h"
#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "Tests/TestEnemies.h"

namespace BossArenaStyleTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	bool HasError(const TArray<FLevelTileIssue>& Issues, const TCHAR* Text)
	{
		return Issues.ContainsByPredicate([Text](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(Text);
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaStylePlanTest, "TypicalShooter.BossArena.Style.Plan", BossArenaStyleTest::Flags)
bool FBossArenaStylePlanTest::RunTest(const FString& Parameters)
{
	const ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	ULevelBossArenaStyle& Style = LevelBiomeTest::GetBossArenaStyle(*Biome);
	Style.Size = {9, 9};
	Style.Height = ELevelRoomHeight::Tall;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomStyles::FillPlanParams(Biome->Rooms, Params);
	int32 Built = 0;
	int32 Tall = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		++Built;
		const FLevelBlock& Arena = Layout.Blocks[Layout.BossArena];
		TestEqual(FString::Printf(TEXT("Seed %d: the style's size"), Seed), Arena.Cells.Num(), 9);
		Tall += Arena.IsTall() ? 1 : 0;
		TestTrue(TEXT("The biome's boss arena style"), LevelRoomStyles::Pick(Biome->Rooms, Layout)[Layout.BossArena] == &Style);
	}
	TestTrue(TEXT("Most boss arenas as high as the style"), Built > 0 && Tall * 2 >= Built);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaStyleBossTest, "TypicalShooter.BossArena.Style.TierBoss", BossArenaStyleTest::Flags)
bool FBossArenaStyleBossTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	LevelBiomeTest::SetBoss(*Biome, ATestEnemy::StaticClass());
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
	Builder->Biome = Biome;
	Builder->Seed = 5;
	Builder->FinishSpawning(FTransform::Identity);
	const TObjectPtr<ALevelArena>* Found = Builder->GetArenas().FindByPredicate([Biome](const ALevelArena* Arena)
	{
		return Arena && Arena->Style == Biome->Rooms.BossArenaStyle;
	});
	if (!TestNotNull(TEXT("An arena in the boss arena style"), Found))
	{
		return false;
	}
	const ALevelArena* Arena = *Found;
	TestTrue(TEXT("Its fight is the tier's boss alone"), Arena->Waves.Num() == 1 && Arena->Waves[0].Enemies.Num() == 1
		&& Arena->Waves[0].Enemies[0].EnemyClass == ATestEnemy::StaticClass() && Arena->Waves[0].Enemies[0].Count == 1);
	for (const ALevelArena* Other : Builder->GetArenas())
	{
		TestTrue(TEXT("The others do not fight it"), Other == Arena || Other->Waves.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaStyleValidationTest, "TypicalShooter.BossArena.Style.Validation", BossArenaStyleTest::Flags)
bool FBossArenaStyleValidationTest::RunTest(const FString& Parameters)
{
	using namespace BossArenaStyleTest;
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	LevelBiomeTest::SetBoss(*Biome, ATestEnemy::StaticClass());
	const auto Check = [Biome]() { return LevelTileValidation::CheckBiome(*Biome); };
	TestFalse(TEXT("A tier with a boss and a boss arena: fine"), HasError(Check(), TEXT("oss")));
	LevelBiomeTest::SetBoss(*Biome, nullptr);
	TestTrue(TEXT("A tier without a boss"), HasError(Check(), TEXT("has no boss")));
	Biome->Tier = nullptr;
	TestTrue(TEXT("No tier"), HasError(Check(), TEXT("No tier")));

	ULevelBossArenaStyle& Style = LevelBiomeTest::GetBossArenaStyle(*Biome);
	TestFalse(TEXT("The style needs no encounter"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("encounter")));
	TestFalse(TEXT("... no puzzle triggers"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("slot object")));
	TestFalse(TEXT("... and has a size"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("no size")));
	Style.Size = {0, 0};
	TestTrue(TEXT("Without a size: an error"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("no size")));
	Biome->Rooms.BossArenaStyle = nullptr;
	TestTrue(TEXT("No boss arena style"), HasError(Check(), TEXT("No boss arena style")));
	return true;
}

#endif

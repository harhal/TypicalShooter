// Tests for run data: validation and picking biomes for exits (Run R1, R3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "KeyCardTestActors.h"
#include "LevelParamsTestDefaults.h"
#include "StoryTestFixture.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"
#include "Misc/DataValidation.h"

namespace RunDataTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FRunLevel MakeLevel(const TArray<const ULevelBiome*>& Biomes, const int32 Level = 1)
	{
		FRunLevel Result;
		Result.Level = Level;
		Result.LayoutProfile = LevelParamsTest::MakeProfile();
		Result.BossClass = AKeyCardTestBoss::StaticClass();
		for (const ULevelBiome* Biome : Biomes)
		{
			Result.Biomes.Add({Biome, 1.f});
		}
		return Result;
	}

	TArray<const ULevelBiome*> MakeBiomes(const int32 Count)
	{
		TArray<const ULevelBiome*> Result;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Result.Add(NewObject<ULevelBiome>());
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunDataValidateTest, "TypicalShooter.Run.Data.Validate", RunDataTest::Flags)
bool FRunDataValidateTest::RunTest(const FString& Parameters)
{
	using namespace RunDataTest;
	URunDefinition* Run = NewObject<URunDefinition>();
	TestEqual(TEXT("A run without levels is a problem"), RunLevels::Validate(*Run).Num(), 1);

	const TArray<const ULevelBiome*> Biomes = MakeBiomes(1);
	Run->Levels = {MakeLevel(Biomes, 1), MakeLevel(Biomes, 50)};
	TestEqual(TEXT("Valid run has no problems"), RunLevels::Validate(*Run).Num(), 0);

	Run->Levels.Add(MakeLevel({}, 10));
	Run->Levels.Add(MakeLevel(Biomes, 0));
	Run->Levels.Add(MakeLevel(Biomes, 101));
	FRunLevel ZeroWeight = MakeLevel(Biomes, 5);
	ZeroWeight.Biomes[0].Weight = 0.f;
	Run->Levels.Add(ZeroWeight);
	Run->Levels.Add(MakeLevel({nullptr}, 5));
	TestEqual(TEXT("Empty biome list, levels out of range, no usable biome: one problem each"), RunLevels::Validate(*Run).Num(), 5);

	Run->Levels = {MakeLevel(Biomes, 1)};
	Run->Levels[0].LayoutProfile = nullptr;
	TestEqual(TEXT("A level without a layout profile: a problem"), RunLevels::Validate(*Run).Num(), 1);

	Run->Levels = {MakeLevel(Biomes, 1)};
	Run->Levels[0].BossClass.Reset();
	TestEqual(TEXT("A level without a boss: a problem"), RunLevels::Validate(*Run).Num(), 1);

	Run->Levels = {MakeLevel(Biomes, 1)};
	Run->Levels[0].BossClass = ATestEnemy::StaticClass();
	TestEqual(TEXT("A boss with no place for the key card: a problem"), RunLevels::Validate(*Run).Num(), 1);
	Run->Levels = {MakeLevel(Biomes, 1)};
	UStoryChapter* Chapter = StoryTest::MakeChapter(StoryTest::FirstEvent());
	Chapter->BossClass = AKeyCardTestBoss::StaticClass();
	Run->Chapters = {Chapter};
	TestEqual(TEXT("The boss of a chapter with one is fine"), RunLevels::Validate(*Run).Num(), 0);
	Chapter->BossClass = ATestEnemy::StaticClass();
	TestEqual(TEXT("... without one: a problem"), RunLevels::Validate(*Run).Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunDataEditorValidationTest, "TypicalShooter.Run.Data.EditorValidation", RunDataTest::Flags)
bool FRunDataEditorValidationTest::RunTest(const FString& Parameters)
{
	using namespace RunDataTest;
	URunDefinition* Run = NewObject<URunDefinition>();
	Run->Levels = {MakeLevel(MakeBiomes(1), 1)};
	FDataValidationContext Context;
	TestEqual(TEXT("The editor accepts a valid run"), Run->IsDataValid(Context), EDataValidationResult::Valid);
	Run->Levels[0].BossClass.Reset();
	TestEqual(TEXT("... not one with a level without a boss"), Run->IsDataValid(Context), EDataValidationResult::Invalid);
	TestEqual(TEXT("... and says so"), Context.GetNumErrors(), 1u);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunDataPickBiomesDistinctTest, "TypicalShooter.Run.Data.PickBiomesDistinct", RunDataTest::Flags)
bool FRunDataPickBiomesDistinctTest::RunTest(const FString& Parameters)
{
	using namespace RunDataTest;
	const TArray<const ULevelBiome*> Biomes = MakeBiomes(3);
	FRunLevel Level = MakeLevel(Biomes);
	Level.Biomes.Add({nullptr, 5.f});
	FRunLevel WithZero = Level;
	WithZero.Biomes.Add({NewObject<ULevelBiome>(), 0.f});

	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FRandomStream Stream(Seed);
		const TArray<const ULevelBiome*> Picked = RunLevels::PickBiomes(WithZero, 3, Stream);
		TestEqual(TEXT("Picks the asked count"), Picked.Num(), 3);
		TSet<const ULevelBiome*> Unique(Picked);
		TestEqual(TEXT("Three distinct biomes"), Unique.Num(), 3);
		for (const ULevelBiome* Biome : Picked)
		{
			TestTrue(TEXT("Only usable biomes"), Biomes.Contains(Biome));
		}
	}

	FRandomStream First(7);
	FRandomStream Second(7);
	TestEqual(TEXT("Same seed, same picks"), RunLevels::PickBiomes(Level, 2, First), RunLevels::PickBiomes(Level, 2, Second));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunDataPickBiomesRepeatTest, "TypicalShooter.Run.Data.PickBiomesRepeatWhenShort", RunDataTest::Flags)
bool FRunDataPickBiomesRepeatTest::RunTest(const FString& Parameters)
{
	using namespace RunDataTest;
	const TArray<const ULevelBiome*> Biomes = MakeBiomes(2);
	FRandomStream Stream(3);
	const TArray<const ULevelBiome*> Picked = RunLevels::PickBiomes(MakeLevel(Biomes), 5, Stream);
	if (!TestEqual(TEXT("Picks the asked count"), Picked.Num(), 5))
	{
		return false;
	}
	TestEqual(TEXT("Both biomes in the first two picks"), TSet<const ULevelBiome*>({Picked[0], Picked[1]}).Num(), 2);
	TestEqual(TEXT("Both biomes in the next two picks"), TSet<const ULevelBiome*>({Picked[2], Picked[3]}).Num(), 2);

	FRandomStream Empty(3);
	TestEqual(TEXT("No usable biome: nothing picked"), RunLevels::PickBiomes(MakeLevel({nullptr}), 2, Empty).Num(), 0);
	return true;
}

#endif

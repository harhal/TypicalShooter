// Tests for the story's chapters (ChapterEnding R2, R5): which one is current, whose boss waits on the last level.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "Run/RunLevels.h"
#include "Story/StoryChapters.h"
#include "StoryTestFixture.h"
#include "Tests/TestEnemies.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryChapterPickTest, "TypicalShooter.Story.Chapter.Pick", RunBuildTest::Flags)
bool FStoryChapterPickTest::RunTest(const FString& Parameters)
{
	const TArray<TObjectPtr<const UStoryChapter>> Chapters = {StoryTest::MakeChapter(StoryTest::FirstEvent()), StoryTest::MakeChapter(StoryTest::SecondEvent())};
	FGameplayTagContainer Events;
	TestTrue(TEXT("A new story: the first chapter"), StoryChapters::PickCurrent(Chapters, Events) == Chapters[0]);
	Events.AddTag(StoryTest::FirstEvent());
	TestTrue(TEXT("The first is over: the second"), StoryChapters::PickCurrent(Chapters, Events) == Chapters[1]);
	Events.AddTag(StoryTest::SecondEvent());
	TestTrue(TEXT("All are over: the last one repeats"), StoryChapters::PickCurrent(Chapters, Events) == Chapters[1]);
	TestNull(TEXT("No chapters: none"), StoryChapters::PickCurrent({}, Events));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryChapterValidateTest, "TypicalShooter.Story.Chapter.Validate", RunBuildTest::Flags)
bool FStoryChapterValidateTest::RunTest(const FString& Parameters)
{
	const TObjectPtr<const UStoryChapter> First = StoryTest::MakeChapter(StoryTest::FirstEvent());
	TestEqual(TEXT("A chapter with its event is fine"), StoryChapters::Validate({First}).Num(), 0);
	TestEqual(TEXT("No chapter in the slot: a problem"), StoryChapters::Validate({First, nullptr}).Num(), 1);
	TestEqual(TEXT("A chapter without an event never ends: a problem"), StoryChapters::Validate({First, StoryTest::MakeChapter(FGameplayTag())}).Num(), 1);
	TestEqual(TEXT("Two chapters with one event end together: a problem"),
		StoryChapters::Validate({First, StoryTest::MakeChapter(StoryTest::FirstEvent())}).Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryChapterLastBossTest, "TypicalShooter.Story.Chapter.LastBoss", RunBuildTest::Flags)
bool FStoryChapterLastBossTest::RunTest(const FString& Parameters)
{
	const RunBuildTest::FRun Run;
	for (FRunLevel& Level : Run.Definition->Levels)
	{
		Level.BossClass = AEnemyCharacter::StaticClass();
	}
	const UStoryChapter* Chapter = StoryTest::MakeChapter(StoryTest::FirstEvent(), ATestEnemy::StaticClass());
	TestTrue(TEXT("The last level: the chapter's boss"), RunLevels::ForChapter(*Run.Definition, 2, Chapter).BossClass.Get() == ATestEnemy::StaticClass());
	TestTrue(TEXT("Others keep their own"), RunLevels::ForChapter(*Run.Definition, 1, Chapter).BossClass.Get() == AEnemyCharacter::StaticClass());
	TestTrue(TEXT("A chapter without a boss: the level's"),
		RunLevels::ForChapter(*Run.Definition, 2, StoryTest::MakeChapter(StoryTest::FirstEvent())).BossClass.Get() == AEnemyCharacter::StaticClass());
	TestTrue(TEXT("No chapter: the level's"), RunLevels::ForChapter(*Run.Definition, 2, nullptr).BossClass.Get() == AEnemyCharacter::StaticClass());

	// In a built level: the run picks the chapter, its boss waits on the arena.
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = RunBuildTest::MakeBiome();
	URunDefinition* Short = NewObject<URunDefinition>();
	Short->Levels = {RunBuildTest::MakeLevel({Biome}, 5, AEnemyCharacter::StaticClass())};
	Short->Chapters = {Chapter};
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Short, nullptr, 7);
	const ALevelArena* Arena = nullptr;
	for (const ALevelArena* Any : Builder->GetArenas())
	{
		Arena = Any && Any->Style == Biome->Rooms.BossArenaStyle ? Any : Arena;
	}
	if (TestNotNull(TEXT("A boss arena"), Arena) && TestEqual(TEXT("One wave"), Arena->Waves.Num(), 1))
	{
		TestTrue(TEXT("The chapter's boss waits there"), Arena->Waves[0].Enemies[0].EnemyClass == ATestEnemy::StaticClass());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryChapterBiomesTest, "TypicalShooter.Story.Chapter.Biomes", RunBuildTest::Flags)
bool FStoryChapterBiomesTest::RunTest(const FString& Parameters)
{
	const RunBuildTest::FRun Run;
	const UStoryChapter* First = StoryTest::MakeChapter(StoryTest::FirstEvent());
	const UStoryChapter* Second = StoryTest::MakeChapter(StoryTest::SecondEvent());
	Run.Definition->Chapters = {First, Second};
	Run.Definition->Levels[1].Biomes[0].FromChapter = Second;
	Run.Definition->Levels[1].Biomes[1].FromChapter = First;
	const auto Count = [&Run](const UStoryChapter* Chapter) { return RunLevels::ForChapter(*Run.Definition, 1, Chapter).Biomes.Num(); };
	TestEqual(TEXT("The first chapter: without the second's biome"), Count(First), 2);
	TestEqual(TEXT("The second chapter: its own and the earlier ones"), Count(Second), 3);

	const int32 Before = RunLevels::Validate(*Run.Definition).Num();
	Run.Definition->Levels[0].Biomes[0].FromChapter = Second;
	TestEqual(TEXT("A level without a biome in the first chapter: a problem"), RunLevels::Validate(*Run.Definition).Num(), Before + 1);
	Run.Definition->Levels[0].Biomes[0].FromChapter = nullptr;
	Run.Definition->Levels[1].Biomes[0].FromChapter = StoryTest::MakeChapter(StoryTest::FirstEvent());
	TestEqual(TEXT("A chapter the run does not have: a problem"), RunLevels::Validate(*Run.Definition).Num(), Before + 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunChapterBiomesTest, "TypicalShooter.Run.Build.ChapterBiomes", RunBuildTest::Flags)
bool FRunChapterBiomesTest::RunTest(const FString& Parameters)
{
	const RunBuildTest::FRun Run;
	const UStoryChapter* Second = StoryTest::MakeChapter(StoryTest::SecondEvent());
	Run.Definition->Chapters = {StoryTest::MakeChapter(StoryTest::FirstEvent()), Second};
	// Without the chapters' say this one would win nearly every roll.
	Run.Definition->Levels[0].Biomes.Add({Run.Biomes[4], 1000.f, Second});
	Run.Definition->Levels[1].Biomes[0].Weight = 1000.f;
	Run.Definition->Levels[1].Biomes[0].FromChapter = Second;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		ShootingTest::FWorldFixture Fixture(true);
		const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Run.Definition, nullptr, Seed);
		TestTrue(TEXT("The first level: no biome of a later chapter"), Builder->Biome == Run.Biomes[0]);
		for (const ALevelExit* Exit : Builder->GetExits())
		{
			TestTrue(TEXT("No lift leads to a biome of a later chapter"), Exit->GetNextParams().Biome != Run.Biomes[1]);
		}
	}
	return true;
}

#endif

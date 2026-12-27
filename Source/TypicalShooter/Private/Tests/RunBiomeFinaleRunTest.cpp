// The finale (RunBiomes R10, bare world): every exit of the run's last level leads to the finale biome; the finale is the
// entrance and one arena whose fight is the finale lift style's boss, no exits; that fight won completes the run.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelParamsTestDefaults.h"
#include "RunBuildTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "Tests/GameLoopNoLobbyScope.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Tests/TestEnemies.h"

namespace RunBiomeFinaleRunTest
{
	struct FFinaleRun
	{
		const ULevelBiome* First = RunBuildTest::MakeBiome();
		const ULevelBiome* Finale = RunBuildTest::MakeBiome();
		URunDefinition* Definition = NewObject<URunDefinition>();

		FFinaleRun()
		{
			LevelBiomeTest::SetBoss(*Finale, ATestEnemy::StaticClass());
			ULevelLayoutProfile* Profile = LevelParamsTest::MakeProfile();
			Profile->Rooms.bFinale = true;
			Definition->Levels = {RunBuildTest::MakeLevel({First}, 5)};
			Definition->Finale = RunBuildTest::MakeLevel({Finale}, 55);
			Definition->Finale.LayoutProfile = Profile;
		}
	};

	bool IsBossFight(const ALevelArena& Arena)
	{
		return Arena.Waves.Num() == 1 && Arena.Waves[0].Enemies.Num() == 1 && Arena.Waves[0].Enemies[0].EnemyClass == ATestEnemy::StaticClass()
			&& Arena.Waves[0].Enemies[0].Count == 1;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeFinaleRunTest, "TypicalShooter.RunBiomes.FinaleRun", RunBuildTest::Flags)
bool FRunBiomeFinaleRunTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeFinaleRunTest;
	// Without a lobby (GameLoop): the run restarts in place.
	const GameLoopTest::FNoLobbyScope NoLobby;
	ShootingTest::FWorldFixture Fixture(true);
	const FFinaleRun Run;
	ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	for (const ALevelExit* Exit : Builder->GetExits())
	{
		TestTrue(TEXT("Every exit of the last level leads to the finale"), Exit->GetNextParams().Biome == Run.Finale && !Exit->GetNextParams().bEndsRun);
		TestNotEqual(TEXT("None of them broken"), Exit->GetStates()->GetState(), ETileState::Broken);
	}
	int32 Completed = 0;
	Builder->GetRunCompletedDelegate().AddLambda([&Completed]() { ++Completed; });
	RunBuildTest::UseFirstExit(Fixture, *Builder);

	TestTrue(TEXT("The finale in its biome"), Builder->Biome == Run.Finale);
	TestEqual(TEXT("At the finale's level"), Builder->GetDifficultyLevel(), 55);
	TestEqual(TEXT("The finale: the entrance and one arena"), Builder->GetLayout().Blocks.Num(), 2);
	TestTrue(TEXT("No exits"), Builder->GetExits().IsEmpty());
	ALevelArena* Arena = Builder->GetArenas().Num() == 1 ? Builder->GetArenas()[0].Get() : nullptr;
	if (!TestNotNull(TEXT("Its arena"), Arena))
	{
		return false;
	}
	TestTrue(TEXT("In the biome's boss arena style"), Arena->Style && Arena->Style == Run.Finale->Rooms.BossArenaStyle);
	TestTrue(TEXT("Its fight: the finale boss alone"), IsBossFight(*Arena));
	TestEqual(TEXT("No run completed before the boss"), Completed, 0);

	// The boss's death ends the fight.
	Arena->GetFightOverDelegate().Broadcast(Arena);
	Fixture.Tick(0.1f);
	TestEqual(TEXT("The won fight completes the run"), Completed, 1);
	TestEqual(TEXT("A new run on its first level"), Builder->GetRunLevelNumber(), 1);
	TestTrue(TEXT("In the first level's biome"), Builder->Biome == Run.First);
	return true;
}

#endif

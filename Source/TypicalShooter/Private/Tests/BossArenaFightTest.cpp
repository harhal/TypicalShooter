// Tests for the fight of the boss arena on a built level (BossArena R5, R18): it waits for every player, seals its door, one
// boss of the level's enemy level steps out at a spawn point; won or with the waves off the door is free again.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "GameFramework/DefaultPawn.h"
#include "HAL/IConsoleManager.h"
#include "LevelBiomeTestFixture.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "RunBuildTestFixture.h"
#include "ShootingTestFixture.h"
#include "Tests/TestEnemies.h"

namespace BossArenaFightTest
{
	/** A run level (enemies of level 5) whose tier's boss is a test enemy. */
	struct FBossLevel
	{
		ShootingTest::FWorldFixture Fixture{true};
		ALevelRoomsBuilder* Builder = nullptr;
		ALevelArena* Arena = nullptr;

		FBossLevel()
		{
			const ULevelBiome* Biome = RunBuildTest::MakeBiome();
			LevelBiomeTest::SetBoss(*Biome, ATestEnemy::StaticClass());
			URunDefinition* Run = NewObject<URunDefinition>();
			Run->Levels = {RunBuildTest::MakeLevel({Biome}, 5)};
			Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Run, nullptr, 7);
			for (ALevelArena* Any : Builder->GetArenas())
			{
				Arena = Any && Any->Style == Biome->Rooms.BossArenaStyle ? Any : Arena;
			}
		}

		FVector In(const FLevelCell& Cell) const { return Builder->GetGeometry().GetCellLocation(Cell) + FVector(0.f, 0.f, 90.f); }
		APawn* SpawnPlayer(const FLevelCell& Cell) const { return Fixture.World->SpawnActor<ADefaultPawn>(In(Cell), FRotator::ZeroRotator); }

		TArray<AEnemyCharacter*> GetEnemies() const
		{
			TArray<AEnemyCharacter*> Enemies;
			for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
			{
				Enemies.Add(*It);
			}
			return Enemies;
		}

		bool IsSealed() const { return Arena->Doors.Num() == 1 && Arena->Doors[0] && Arena->Doors[0]->IsArenaLocked(); }
	};

	/** The enemy waves off until the end of the test. */
	struct FNoWavesScope
	{
		IConsoleVariable* Waves = IConsoleManager::Get().FindConsoleVariable(TEXT("TypicalShooter.Enemies.Waves"));
		const bool bBefore = Waves->GetBool();
		FNoWavesScope() { Waves->Set(false); }
		~FNoWavesScope() { Waves->Set(bBefore); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaFightTest, "TypicalShooter.BossArena.Fight.Boss", RunBuildTest::Flags)
bool FBossArenaFightTest::RunTest(const FString& Parameters)
{
	const BossArenaFightTest::FBossLevel Level;
	if (!TestNotNull(TEXT("The boss arena"), Level.Arena))
	{
		return false;
	}
	// Its first cell is in the middle: clear of the doorway.
	Level.SpawnPlayer(Level.Arena->Cells[0]);
	APawn* Late = Level.SpawnPlayer(Level.Builder->GetLayout().GetElevatorCell(Level.Builder->GetLayout().Entrance));
	Level.Fixture.Tick(3.f);
	TestTrue(TEXT("It waits for the other player"), Level.Arena->GetState() == ELevelArenaState::Gathering && Level.GetEnemies().IsEmpty());

	Late->SetActorLocation(Level.In(Level.Arena->Cells[0]) + FVector(50.f, 0.f, 0.f));
	Level.Fixture.Tick(3.f);
	TestTrue(TEXT("Everybody inside: the fight, its only door sealed"), Level.Arena->IsFighting() && Level.IsSealed());
	const TArray<AEnemyCharacter*> Enemies = Level.GetEnemies();
	if (!TestEqual(TEXT("One boss"), Enemies.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("At the level of the level's enemies"), Enemies[0]->GetEnemyLevel(), 5);
	const FVector At = Enemies[0]->GetActorLocation();
	TestTrue(TEXT("At a spawn point"), Level.Arena->SpawnPoints.ContainsByPredicate([&](const FTransform& Point)
	{
		return FVector::Dist2D(Point.GetLocation(), At) < Level.Builder->GetGeometry().TileSize * 0.5f;
	}));

	Enemies[0]->Destroy();
	Level.Fixture.Tick(1.f);
	TestTrue(TEXT("The boss dead: won, the door is free"), Level.Arena->IsCleared() && !Level.IsSealed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaFightNoWavesTest, "TypicalShooter.BossArena.Fight.NoWaves", RunBuildTest::Flags)
bool FBossArenaFightNoWavesTest::RunTest(const FString& Parameters)
{
	const BossArenaFightTest::FNoWavesScope NoWaves;
	const BossArenaFightTest::FBossLevel Level;
	if (!TestNotNull(TEXT("The boss arena"), Level.Arena))
	{
		return false;
	}
	Level.SpawnPlayer(Level.Arena->Cells[0]);
	Level.Fixture.Tick(3.f);
	TestTrue(TEXT("Won at once, without the boss"), Level.Arena->IsCleared() && !Level.IsSealed() && Level.GetEnemies().IsEmpty());
	return true;
}

#endif

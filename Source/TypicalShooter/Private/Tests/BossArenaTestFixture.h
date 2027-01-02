// A level built around its boss arena (BossArena): a run level whose boss is a test enemy, a player to walk in.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "GameFramework/DefaultPawn.h"
#include "HAL/IConsoleManager.h"
#include "KeyCardTestActors.h"
#include "LevelBiomeTestFixture.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "RunBuildTestFixture.h"
#include "ShootingTestFixture.h"

namespace BossArenaTest
{
	/** A run level (enemies of level 5) whose boss is a test enemy. */
	struct FBossLevel
	{
		ShootingTest::FWorldFixture Fixture{true};
		ALevelRoomsBuilder* Builder = nullptr;
		ALevelArena* Arena = nullptr;

		explicit FBossLevel(const int32 Seed = 7, const TSubclassOf<AEnemyCharacter> BossClass = AKeyCardTestBoss::StaticClass())
		{
			const ULevelBiome* Biome = RunBuildTest::MakeBiome();
			URunDefinition* Run = NewObject<URunDefinition>();
			// A level after it, with a biome for every lift: the last one has no bonus lifts.
			Run->Levels = {RunBuildTest::MakeLevel({Biome}, 5, BossClass),
				RunBuildTest::MakeLevel({RunBuildTest::MakeBiome(), RunBuildTest::MakeBiome(), RunBuildTest::MakeBiome(), RunBuildTest::MakeBiome()}, 9)};
			Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Run, nullptr, Seed);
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

		/** A player walks in, the boss comes out. */
		void CallBoss()
		{
			SpawnPlayer(Arena->Cells[0]);
			Fixture.Tick(3.f);
		}

		/** ... and is gone; what he wore lies on the floor. */
		void BeatBoss()
		{
			CallBoss();
			for (AEnemyCharacter* Enemy : GetEnemies())
			{
				Enemy->Destroy();
			}
			Fixture.Tick(2.f);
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

#endif

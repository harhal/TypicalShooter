// Tests for the run in the layered level builder (bare world): the first level from the run, exits leading to the next
// run level's biomes, the builder without a run unchanged, the loot level from the run, exit signs and the run's end
// the enemies' level and arena styles (Run R2-R8, R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestActors.h"
#include "RunBuildTestFixture.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "Misc/ScopeExit.h"
#include "Shop/LevelShopOffer.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/RunDefinition.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildFirstLevelTest, "TypicalShooter.Run.Build.FirstLevelFromRun", RunBuildTest::Flags)
bool FRunBuildFirstLevelTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FRun Run;
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	if (!TestTrue(TEXT("Built"), Builder->GetLayout().Blocks.Num() > 0))
	{
		return false;
	}
	TestTrue(TEXT("Biome of the run's first level"), Builder->Biome == Run.Biomes[0]);
	TestEqual(TEXT("Run level number 1"), Builder->GetRunLevelNumber(), 1);
	TestEqual(TEXT("Level of the run's first level"), Builder->GetDifficultyLevel(), 5);
	TestEqual(TEXT("Replicated: run level number"), Builder->GetBuildInfo().RunLevelNumber, 1);
	TestEqual(TEXT("Replicated: level"), Builder->GetBuildInfo().Level, 5);
	TestTrue(TEXT("Replicated: biome"), Builder->GetBuildInfo().Biome == Run.Biomes[0]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildExitsTest, "TypicalShooter.Run.Build.ExitsFromNextLevel", RunBuildTest::Flags)
bool FRunBuildExitsTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FRun Run;
	const TArray<const ULevelBiome*> Second = {Run.Biomes[1], Run.Biomes[2], Run.Biomes[3]};

	// A level with a bonus elevator: its exits must lead to different biomes.
	ALevelRoomsBuilder* Builder = nullptr;
	for (int32 Seed = 1; Seed <= 40 && !Builder; ++Seed)
	{
		ALevelRoomsBuilder* Candidate = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, Seed);
		if (Candidate->GetExits().Num() > 1)
		{
			Builder = Candidate;
		}
		else
		{
			Candidate->Destroy();
		}
	}
	if (!TestNotNull(TEXT("Some seed has a bonus elevator"), Builder))
	{
		return false;
	}

	TSet<const ULevelBiome*> ExitBiomes;
	for (const ALevelExit* Exit : Builder->GetExits())
	{
		const FLevelParams& Next = Exit->GetNextParams();
		TestTrue(TEXT("Exit leads to a biome of the run's second level"), Second.Contains(Next.Biome.Get()));
		TestEqual(TEXT("Exit carries the second level's level"), Next.Level, 20);
		ExitBiomes.Add(Next.Biome);
	}
	TestEqual(TEXT("Exits lead to different biomes"), ExitBiomes.Num(), FMath::Min(3, Builder->GetExits().Num()));

	ALevelExit* Exit = Builder->GetExits()[0];
	const ULevelBiome* Chosen = Exit->GetNextParams().Biome;
	RunBuildTest::UseFirstExit(Fixture, *Builder);
	TestEqual(TEXT("Run level number 2"), Builder->GetRunLevelNumber(), 2);
	TestEqual(TEXT("Level of the second level"), Builder->GetDifficultyLevel(), 20);
	TestTrue(TEXT("The chosen exit's biome"), Builder->Biome == Chosen);
	for (const ALevelExit* NextExit : Builder->GetExits())
	{
		TestTrue(TEXT("Next exits lead to the third level's biome"), NextExit->GetNextParams().Biome == Run.Biomes[4]);
		TestEqual(TEXT("Next exits carry the third level's level"), NextExit->GetNextParams().Level, 30);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildWithoutRunTest, "TypicalShooter.Run.Build.WithoutRunUnchanged", RunBuildTest::Flags)
bool FRunBuildWithoutRunTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = MakeBiome();
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	if (!TestTrue(TEXT("Built"), Builder->GetExits().Num() > 0))
	{
		return false;
	}
	TestTrue(TEXT("Its own biome"), Builder->Biome == Biome);
	TestEqual(TEXT("No run level number"), Builder->GetRunLevelNumber(), 0);
	TestTrue(TEXT("Exit leads to the same biome"), Builder->GetExits()[0]->GetNextParams().Biome == Biome);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildLootLevelTest, "TypicalShooter.Run.Build.LootLevelFromRun", RunBuildTest::Flags)
bool FRunBuildLootLevelTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FRun Run;
	ULevelGenSettings* Settings = GetMutableDefault<ULevelGenSettings>();
	const int32 SavedLootLevel = Settings->DefaultLootLevel;
	Settings->DefaultLootLevel = 77;
	ON_SCOPE_EXIT { Settings->DefaultLootLevel = SavedLootLevel; };

	// A level with a bonus elevator, so both kinds of loot holders are checked.
	auto SpawnWithBonus = [&Fixture](const URunDefinition* Definition, const ULevelBiome* Biome) -> ALevelRoomsBuilder*
	{
		for (int32 Seed = 1; Seed <= 40; ++Seed)
		{
			ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Definition, Biome, Seed);
			if (!Builder->GetBonusElevators().IsEmpty() && !Builder->GetArenas().IsEmpty())
			{
				return Builder;
			}
			Builder->Destroy();
		}
		return nullptr;
	};

	ALevelRoomsBuilder* Builder = SpawnWithBonus(Run.Definition, nullptr);
	if (!TestNotNull(TEXT("Some seed has arenas and a bonus elevator"), Builder))
	{
		return false;
	}
	for (const ALevelArena* Arena : Builder->GetArenas())
	{
		TestEqual(TEXT("Arena rewards at the run level's level, not the default one"), Arena->LootLevel, 5);
	}
	for (const ALevelBonusElevator* Elevator : Builder->GetBonusElevators())
	{
		TestEqual(TEXT("Bonus elevator reward at the run level's level"), Elevator->LootLevel, 5);
	}
	Builder->Destroy();

	const ALevelRoomsBuilder* WithoutRun = SpawnWithBonus(nullptr, Run.Biomes[0]);
	if (!TestNotNull(TEXT("Without a run: built"), WithoutRun))
	{
		return false;
	}
	TestEqual(TEXT("Without a run: the default loot level from the settings"), WithoutRun->GetArenas()[0]->LootLevel, 77);
	TestEqual(TEXT("Without a run: bonus elevator at the default loot level"), WithoutRun->GetBonusElevators()[0]->LootLevel, 77);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildRewardContainerTest, "TypicalShooter.Run.Build.RewardContainerFromTiles", RunBuildTest::Flags)
bool FRunBuildRewardContainerTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	// Each room's reward lies in its own set's container: a shop offer (arenas), a mechanism (reward rooms), elevators' own.
	const FRun Run;
	for (const ULevelBiome* Biome : Run.Biomes)
	{
		LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetArenaStyle(*Biome), ELevelTileRole::Container, ALevelShopOffer::StaticClass());
		LevelBiomeTest::ReplaceTile(*Biome->Rooms.RewardRoomStyle, ELevelTileRole::Container, ALevelMechanism::StaticClass());
		LevelBiomeTest::ReplaceTile(*Biome->Rooms.ElevatorStyle, ELevelTileRole::Container, ALevelTileTestContainer::StaticClass());
	}
	ALevelRoomsBuilder* Builder = nullptr;
	for (int32 Seed = 1; Seed <= 40 && !Builder; ++Seed)
	{
		ALevelRoomsBuilder* Candidate = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, Seed);
		if (!Candidate->GetBonusElevators().IsEmpty() && !Candidate->GetArenas().IsEmpty())
		{
			Builder = Candidate;
		}
		else
		{
			Candidate->Destroy();
		}
	}
	if (!TestNotNull(TEXT("Some seed has arenas and a bonus elevator"), Builder))
	{
		return false;
	}
	for (const ALevelArena* Arena : Builder->GetArenas())
	{
		for (const FLevelArenaReward& Reward : Arena->Rewards)
		{
			const int32 Block = Builder->GetLayout().GetBlockAt(Builder->GetGeometry().FindCell(Reward.Location + FVector(0.0, 0.0, 1.0)));
			const bool bArena = Builder->GetLayout().Blocks.IsValidIndex(Block) && Builder->GetLayout().Blocks[Block].IsArena();
			TestTrue(TEXT("A reward in its room's container tile"), Reward.ContainerClass == (bArena ? ALevelShopOffer::StaticClass() : ALevelMechanism::StaticClass()));
		}
	}
	for (const ALevelBonusElevator* Elevator : Builder->GetBonusElevators())
	{
		TestTrue(TEXT("Bonus elevator reward in the elevator set's container"), Elevator->Reward.ContainerClass == ALevelTileTestContainer::StaticClass());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildExitSignTest, "TypicalShooter.Run.Build.ExitSign", RunBuildTest::Flags)
bool FRunBuildExitSignTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FRun Run;
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	if (!TestTrue(TEXT("Built"), Builder->GetExits().Num() > 0))
	{
		return false;
	}
	const ALevelExit* Exit = Builder->GetExits()[0];
	TestEqual(TEXT("Exit leads to run level 2"), Exit->GetNextParams().RunLevelNumber, 2);
	TestEqual(TEXT("Of 3"), Exit->GetNextParams().RunLevelCount, 3);
	TestFalse(TEXT("Does not end the run"), Exit->GetNextParams().bEndsRun);
	const FString Biome = Exit->GetNextParams().Biome->DisplayName.ToString();
	const FString Sign = Exit->GetSign()->Text.ToString();
	TestTrue(TEXT("Sign: biome and level number"), Sign.Contains(FString::Printf(TEXT("%s · 2 / 3"), *Biome)));
	TestTrue(TEXT("Interaction name: biome and level number"),
		IPlayerInteractive::Execute_GetInteractionName(Exit).ToString().Contains(FString::Printf(TEXT("%s · 2 / 3"), *Biome)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildCompletesTest, "TypicalShooter.Run.Build.CompletesAfterLastLevel", RunBuildTest::Flags)
bool FRunBuildCompletesTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FRun Run;
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	int32 Completed = 0;
	Builder->GetRunCompletedDelegate().AddLambda([&Completed]() { ++Completed; });
	UseFirstExit(Fixture, *Builder);
	UseFirstExit(Fixture, *Builder);
	if (!TestEqual(TEXT("On the last run level"), Builder->GetRunLevelNumber(), 3))
	{
		return false;
	}
	for (const ALevelExit* Exit : Builder->GetExits())
	{
		TestTrue(TEXT("The last level's exits end the run"), Exit->GetNextParams().bEndsRun);
		TestTrue(TEXT("Their sign says so"), Exit->GetSign()->Text.ToString().Contains(TEXT("RUN COMPLETE")));
		TestTrue(TEXT("So does their name"), IPlayerInteractive::Execute_GetInteractionName(Exit).ToString().Contains(TEXT("Run complete")));
	}

	const int32 FirstRunSeed = Builder->GetRunSeed();
	UseFirstExit(Fixture, *Builder);
	TestEqual(TEXT("The run completed once"), Completed, 1);
	TestEqual(TEXT("A new run: level 1"), Builder->GetRunLevelNumber(), 1);
	TestEqual(TEXT("At the first level's level"), Builder->GetDifficultyLevel(), 5);
	TestTrue(TEXT("In the first level's biome"), Builder->Biome == Run.Biomes[0]);
	TestNotEqual(TEXT("With a new run seed"), Builder->GetRunSeed(), FirstRunSeed);
	TestEqual(TEXT("Its exits lead to run level 2 again"), Builder->GetExits()[0]->GetNextParams().RunLevelNumber, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildEnemyLevelTest, "TypicalShooter.Run.Build.EnemyLevelFromRun", RunBuildTest::Flags)
bool FRunBuildEnemyLevelTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FRun Run;
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	if (!TestTrue(TEXT("Built with arenas"), Builder->GetArenas().Num() > 0))
	{
		return false;
	}
	for (const ALevelArena* Arena : Builder->GetArenas())
	{
		TestEqual(TEXT("Arena enemies at the run level's level"), Arena->EnemyLevel, 5);
	}

	// A fight spawns its enemies (the boss of a bonus elevator too) at the arena's level.
	FEnemyWave Wave;
	Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 2});
	ALevelArena* Arena = Builder->GetArenas()[0];
	TestTrue(TEXT("The fight starts"), Arena->StartFight({Wave}));
	Fixture.Tick(Arena->FirstWaveDelay + 0.5f);
	int32 Spawned = 0;
	for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
	{
		++Spawned;
		TestEqual(TEXT("Spawned at the arena's level"), It->GetEnemyLevel(), 5);
	}
	TestEqual(TEXT("The wave spawned"), Spawned, 2);

	const ALevelRoomsBuilder* WithoutRun = SpawnBuilder(*Fixture.World, nullptr, Run.Biomes[0], 7);
	TestEqual(TEXT("Without a run: level 1"), WithoutRun->GetArenas()[0]->EnemyLevel, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildArenaStylesTest, "TypicalShooter.Run.Build.ArenaStyles", RunBuildTest::Flags)
bool FRunBuildArenaStylesTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	auto Entry = [](const ULevelArenaStyle* Style)
	{
		FLevelArenaStyleEntry Result;
		Result.Style = Style;
		return Result;
	};
	auto MakeStyle = [](const int32 WaveCount)
	{
		ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
		ULevelEncounter* Encounter = NewObject<ULevelEncounter>(Style);
		Encounter->MinWaves = Encounter->MaxWaves = WaveCount;
		FLevelEncounterEnemy& Enemy = Encounter->Enemies.AddDefaulted_GetRef();
		Enemy.EnemyClass = AEnemyCharacter::StaticClass();
		Style->Encounter = Encounter;
		return Style;
	};
	const ULevelArenaStyle* Big = MakeStyle(1);
	const ULevelArenaStyle* Small = MakeStyle(3);
	const FRun Run;
	for (const ULevelBiome* Biome : Run.Biomes)
	{
		FLevelBiomeRooms& Rooms = const_cast<ULevelBiome*>(Biome)->Rooms;
		Rooms.BigArenaStyles = {Entry(Big)};
		Rooms.SmallArenaStyles = {Entry(Small)};
	}

	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	TArray<ELevelRoomKind> ArenaKinds;
	for (const FLevelBlock& Block : Builder->GetLayout().Blocks)
	{
		if (Block.IsArena())
		{
			ArenaKinds.Add(Block.Kind);
		}
	}
	if (!TestEqual(TEXT("An arena actor per arena block"), Builder->GetArenas().Num(), ArenaKinds.Num()) || ArenaKinds.IsEmpty())
	{
		return false;
	}
	for (int32 Index = 0; Index < ArenaKinds.Num(); ++Index)
	{
		const ALevelArena* Arena = Builder->GetArenas()[Index];
		const bool bBig = ArenaKinds[Index] == ELevelRoomKind::BigArena;
		TestTrue(TEXT("The style of its kind"), Arena->Style == (bBig ? Big : Small));
		if (!TestEqual(TEXT("Waves rolled from the style"), Arena->Waves.Num(), bBig ? 1 : 3) || !Arena->Style)
		{
			continue;
		}
		const int32 Budget = FMath::FloorToInt(Arena->Style->Encounter->GetWaveBudget(5) + KINDA_SMALL_NUMBER);
		TestEqual(TEXT("At the run level's budget"), Arena->Waves[0].Enemies[0].Count, Budget);
	}

	// No arena styles: no fight (the biome has no wave pool any more, BiomeSettings R6a).
	ULevelBiome* Plain = MakeBiome();
	Plain->Rooms.BigArenaStyles.Reset();
	Plain->Rooms.SmallArenaStyles.Reset();
	const ALevelRoomsBuilder* WithoutStyles = SpawnBuilder(*Fixture.World, nullptr, Plain, 7);
	const ALevelArena* Arena = WithoutStyles->GetArenas()[0];
	TestNull(TEXT("No style"), Arena->Style.Get());
	TestEqual(TEXT("No waves"), Arena->Waves.Num(), 0);
	return true;
}

#endif

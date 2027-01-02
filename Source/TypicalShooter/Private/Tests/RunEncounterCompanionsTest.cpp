// Companions of an encounter (BloodAndLeech R10a, no world): they come beside the budget and do not change who is rolled.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelParamsTestDefaults.h"
#include "Misc/DataValidation.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestEnemies.h"
#include "Tests/TestLeech.h"

namespace RunEncounterCompanionsTest
{
	FLevelEncounterEnemy Fighter(const float Cost)
	{
		FLevelEncounterEnemy Enemy;
		Enemy.EnemyClass = ATestEnemy::StaticClass();
		Enemy.Cost = Cost;
		return Enemy;
	}

	FLevelEncounterCompanion Leech(const int32 Count, const int32 MinLevel, const int32 MaxAlive)
	{
		FLevelEncounterCompanion Companion;
		Companion.EnemyClass = ATestEnemyLeech::StaticClass();
		Companion.Count = Count;
		Companion.MinLevel = MinLevel;
		Companion.MaxAlive = MaxAlive;
		return Companion;
	}

	bool IsValid(const ULevelEncounter& Encounter)
	{
		FDataValidationContext Context;
		return Encounter.IsDataValid(Context) != EDataValidationResult::Invalid;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterCompanionsBudgetTest, "TypicalShooter.Run.Encounter.Companions.BesideTheBudget", ShootingTest::Flags)
bool FRunEncounterCompanionsBudgetTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterCompanionsTest;
	ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
	Encounter->Enemies = {Fighter(1.f), Fighter(2.f)};
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		Encounter->Companions.Reset();
		FRandomStream Alone(Seed);
		const TArray<FEnemyWave> Before = LevelArenaWaves::Roll(*Encounter, 40, Alone);
		Encounter->Companions = {Leech(2, 1, 3)};
		FRandomStream Together(Seed);
		const TArray<FEnemyWave> After = LevelArenaWaves::Roll(*Encounter, 40, Together);
		TestEqual(TEXT("The stream goes on from the same place"), Together.GetCurrentSeed(), Alone.GetCurrentSeed());
		if (!TestEqual(TEXT("As many waves"), After.Num(), Before.Num()))
		{
			continue;
		}
		for (int32 Index = 0; Index < After.Num(); ++Index)
		{
			if (TestEqual(TEXT("One entry more"), After[Index].Enemies.Num(), Before[Index].Enemies.Num() + 1))
			{
				TestEqual(TEXT("The fighters are the same"), After[Index].Enemies[0].Count, Before[Index].Enemies[0].Count);
				const FEnemyWaveEntry& Companion = After[Index].Enemies.Last();
				TestTrue(TEXT("The companion with its numbers"),
					Companion.EnemyClass == ATestEnemyLeech::StaticClass() && Companion.Count == 2 && Companion.MaxAlive == 3 && Companion.bLimitOnWholeLevel);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterCompanionsInsteadTest, "TypicalShooter.Run.Encounter.Companions.LimitedHasASubstitute", ShootingTest::Flags)
bool FRunEncounterCompanionsInsteadTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterCompanionsTest;
	ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
	Encounter->Enemies = {Fighter(1.f), Fighter(1.f), Fighter(3.f)};
	Encounter->Enemies[1].EnemyClass = ATestEnemyLeech::StaticClass();
	Encounter->Enemies[1].MaxAlive = 2;
	Encounter->Enemies[2].EnemyClass = ATestEnemyCyberDog::StaticClass();
	int32 Limited = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FRandomStream Stream(Seed);
		for (const FEnemyWave& Wave : LevelArenaWaves::Roll(*Encounter, 40, Stream))
		{
			for (const FEnemyWaveEntry& Entry : Wave.Enemies)
			{
				const bool bLimited = Entry.EnemyClass == ATestEnemyLeech::StaticClass();
				Limited += bLimited ? 1 : 0;
				TestEqual(TEXT("The limit goes along"), Entry.MaxAlive, bLimited ? 2 : 0);
				TestFalse(TEXT("It is the arena's, not the level's"), Entry.bLimitOnWholeLevel);
				TestTrue(TEXT("Its place costs as much: a fighter that fits it"), Entry.Substitute == (bLimited ? ATestEnemy::StaticClass() : nullptr));
			}
		}
	}
	TestTrue(TEXT("It was rolled"), Limited > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterCompanionsLevelTest, "TypicalShooter.Run.Encounter.Companions.MinLevel", ShootingTest::Flags)
bool FRunEncounterCompanionsLevelTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterCompanionsTest;
	ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
	Encounter->Enemies = {Fighter(1.f)};
	Encounter->Companions = {Leech(1, 10, 1)};
	auto EntriesAt = [Encounter](const int32 Level)
	{
		FRandomStream Stream(1);
		const TArray<FEnemyWave> Waves = LevelArenaWaves::Roll(*Encounter, Level, Stream);
		return Waves.IsEmpty() ? 0 : Waves[0].Enemies.Num();
	};
	TestEqual(TEXT("Below its level only fighters"), EntriesAt(9), 1);
	TestEqual(TEXT("From its level on"), EntriesAt(10), 2);
	Encounter->Enemies.Reset();
	TestEqual(TEXT("Nobody to fight: no waves of companions alone"), EntriesAt(10), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterCompanionsValidationTest, "TypicalShooter.Run.Encounter.Companions.Validation", ShootingTest::Flags)
bool FRunEncounterCompanionsValidationTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterCompanionsTest;
	ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
	Encounter->Enemies = {Fighter(1.f)};
	Encounter->Companions = {Leech(1, 1, 3)};
	TestTrue(TEXT("A peaceful companion"), IsValid(*Encounter));
	Encounter->Companions[0].EnemyClass = ATestEnemy::StaticClass();
	TestFalse(TEXT("A fighter must be bought"), IsValid(*Encounter));
	Encounter->Companions[0].EnemyClass = nullptr;
	TestFalse(TEXT("No class"), IsValid(*Encounter));
	Encounter->Companions.Reset();
	Encounter->Enemies.Add(Fighter(1.f));
	Encounter->Enemies.Last().EnemyClass = ATestEnemyLeech::StaticClass();
	TestFalse(TEXT("Nobody waits for its death: without a limit they would pile up"), IsValid(*Encounter));
	Encounter->Enemies.Last().MaxAlive = 2;
	TestTrue(TEXT("With a limit it may take a fighter's place"), IsValid(*Encounter));
	Encounter->Enemies.RemoveAt(0);
	TestFalse(TEXT("But somebody has to fight"), IsValid(*Encounter));
	return true;
}

#endif

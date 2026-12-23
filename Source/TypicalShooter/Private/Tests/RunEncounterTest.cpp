// Tests for encounters (no world): rolling a fight's waves from the encounter's enemy pool and level budget (Run R11, R13,
// BiomeSettings R6a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "LevelParamsTestDefaults.h"
#include "Misc/DataValidation.h"
#include "Tests/TestEnemies.h"

namespace RunEncounterTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Budget 3 at level 1, 12 at level 100 (linear); 2 waves. */
	ULevelEncounter* MakeEncounter()
	{
		ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
		Encounter->MinWaves = 2;
		Encounter->MaxWaves = 2;
		FRichCurve* Budget = Encounter->WaveBudget.GetRichCurve();
		Budget->Reset();
		Budget->SetKeyInterpMode(Budget->AddKey(1.f, 3.f), RCIM_Linear);
		Budget->SetKeyInterpMode(Budget->AddKey(100.f, 12.f), RCIM_Linear);
		return Encounter;
	}

	FLevelEncounterEnemy Enemy(const TSubclassOf<AEnemyCharacter> Class, const float Cost, const int32 MinLevel = 1)
	{
		FLevelEncounterEnemy Result;
		Result.EnemyClass = Class;
		Result.Cost = Cost;
		Result.MinLevel = MinLevel;
		return Result;
	}

	/** Enemies in the first wave; 0 without waves. */
	int32 FirstCount(const TArray<FEnemyWave>& Waves);

	int32 CountOf(const FEnemyWave& Wave, const UClass* Class = nullptr)
	{
		int32 Count = 0;
		for (const FEnemyWaveEntry& Entry : Wave.Enemies)
		{
			Count += !Class || Entry.EnemyClass == Class ? Entry.Count : 0;
		}
		return Count;
	}

	int32 FirstCount(const TArray<FEnemyWave>& Waves)
	{
		return Waves.IsEmpty() ? 0 : CountOf(Waves[0]);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterBudgetTest, "TypicalShooter.Run.Encounter.WaveBudget", RunEncounterTest::Flags)
bool FRunEncounterBudgetTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterTest;
	ULevelEncounter* Encounter = MakeEncounter();
	Encounter->Enemies = {Enemy(ATestEnemy::StaticClass(), 1.f)};

	FRandomStream Low(1);
	const TArray<FEnemyWave> AtLevel1 = LevelArenaWaves::Roll(*Encounter, 1, Low);
	if (!TestEqual(TEXT("Wave count from the style"), AtLevel1.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("Level 1: budget 3 of cost-1 enemies"), CountOf(AtLevel1[0]), 3);
	TestEqual(TEXT("Every wave spends the budget"), CountOf(AtLevel1[1]), 3);

	FRandomStream High(1);
	const TArray<FEnemyWave> AtLevel100 = LevelArenaWaves::Roll(*Encounter, 100, High);
	TestEqual(TEXT("Level 100: budget 12"), FirstCount(AtLevel100), 12);

	Encounter->Enemies = {Enemy(ATestEnemy::StaticClass(), 2.f)};
	FRandomStream Costly(1);
	TestEqual(TEXT("Cost 2, budget 3: one enemy, the rest does not buy another"), FirstCount(LevelArenaWaves::Roll(*Encounter, 1, Costly)), 1);

	Encounter->MinWaves = 1;
	Encounter->MaxWaves = 3;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FRandomStream Stream(Seed);
		const int32 Waves = LevelArenaWaves::Roll(*Encounter, 1, Stream).Num();
		TestTrue(TEXT("Wave count within the style's range"), Waves >= 1 && Waves <= 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterMinLevelTest, "TypicalShooter.Run.Encounter.MinLevel", RunEncounterTest::Flags)
bool FRunEncounterMinLevelTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterTest;
	ULevelEncounter* Encounter = MakeEncounter();
	// The same class twice: told apart by cost (cheap = 1 per enemy, from level 1; elite = 3, from level 50).
	Encounter->Enemies = {Enemy(ATestEnemy::StaticClass(), 1.f), Enemy(ATestEnemy::StaticClass(), 3.f, 50)};
	Encounter->MaxEnemiesPerWave = 100;

	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FRandomStream Stream(Seed);
		TestEqual(TEXT("Level 10: only cost-1 enemies, the whole budget (about 3.8) as enemies"),
			FirstCount(LevelArenaWaves::Roll(*Encounter, 10, Stream)), 3);
	}
	bool bEliteSeen = false;
	for (int32 Seed = 1; Seed <= 20 && !bEliteSeen; ++Seed)
	{
		FRandomStream Stream(Seed);
		// Budget at 60 is about 8: fewer than 8 enemies means an elite was bought.
		bEliteSeen = FirstCount(LevelArenaWaves::Roll(*Encounter, 60, Stream)) < 8;
	}
	TestTrue(TEXT("Level 60: elites appear"), bEliteSeen);

	Encounter->MaxEnemiesPerWave = 2;
	FRandomStream Capped(1);
	TestEqual(TEXT("At most MaxEnemiesPerWave"), FirstCount(LevelArenaWaves::Roll(*Encounter, 100, Capped)), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterAtLeastOneTest, "TypicalShooter.Run.Encounter.AtLeastOneEnemy", RunEncounterTest::Flags)
bool FRunEncounterAtLeastOneTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterTest;
	ULevelEncounter* Encounter = MakeEncounter();
	Encounter->Enemies = {Enemy(ATestEnemy::StaticClass(), 5.f), Enemy(ATestEnemy::StaticClass(), 20.f)};
	FRandomStream Stream(1);
	const TArray<FEnemyWave> Waves = LevelArenaWaves::Roll(*Encounter, 1, Stream);
	TestEqual(TEXT("Budget 3 buys nothing: the cheapest enemy anyway"), FirstCount(Waves), 1);

	Encounter->Enemies = {Enemy(nullptr, 1.f), Enemy(ATestEnemy::StaticClass(), 1.f, 90)};
	FRandomStream None(1);
	TestEqual(TEXT("No enemy available at the level: no waves"), LevelArenaWaves::Roll(*Encounter, 1, None).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterValidationTest, "TypicalShooter.Run.Encounter.Validation", RunEncounterTest::Flags)
bool FRunEncounterValidationTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterTest;
	auto IsValid = [](const ULevelEncounter& Encounter)
	{
		FDataValidationContext Context;
		return Encounter.IsDataValid(Context) != EDataValidationResult::Invalid;
	};
	ULevelEncounter* Encounter = MakeEncounter();
	TestFalse(TEXT("Nobody to field"), IsValid(*Encounter));
	Encounter->Enemies = {Enemy(ATestEnemy::StaticClass(), 1.f)};
	TestTrue(TEXT("Enemies, a budget and waves"), IsValid(*Encounter));
	Encounter->MaxWaves = Encounter->MinWaves - 1;
	TestFalse(TEXT("Fewer waves at most than at least"), IsValid(*Encounter));
	Encounter->MaxWaves = Encounter->MinWaves;
	Encounter->WaveBudget.GetRichCurve()->Reset();
	TestFalse(TEXT("No budget"), IsValid(*Encounter));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEncounterDeterministicTest, "TypicalShooter.Run.Encounter.Deterministic", RunEncounterTest::Flags)
bool FRunEncounterDeterministicTest::RunTest(const FString& Parameters)
{
	using namespace RunEncounterTest;
	ULevelEncounter* Encounter = MakeEncounter();
	Encounter->MinWaves = 1;
	Encounter->MaxWaves = 4;
	Encounter->Enemies = {Enemy(ATestEnemy::StaticClass(), 1.f), Enemy(ATestEnemy::StaticClass(), 2.f)};
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FRandomStream First(Seed);
		FRandomStream Second(Seed);
		const TArray<FEnemyWave> A = LevelArenaWaves::Roll(*Encounter, 40, First);
		const TArray<FEnemyWave> B = LevelArenaWaves::Roll(*Encounter, 40, Second);
		if (!TestEqual(TEXT("Same seed, same wave count"), A.Num(), B.Num()))
		{
			continue;
		}
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			TestEqual(TEXT("Same seed, same wave"), CountOf(A[Index]), CountOf(B[Index]));
		}
	}
	return true;
}

#endif

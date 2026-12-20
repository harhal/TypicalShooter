// Exit biomes without repeats (RunBiomes R9): distinct, none visited in this run, the main exit first; exits left without
// a biome get none (broken lifts).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelBiome.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"

namespace RunBiomePickUnvisitedTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FRunLevel MakeLevel(const TArray<const ULevelBiome*>& Biomes)
	{
		FRunLevel Level;
		for (const ULevelBiome* Biome : Biomes)
		{
			Level.Biomes.Add({Biome, 1.f});
		}
		return Level;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomePickUnvisitedTest, "TypicalShooter.RunBiomes.PickUnvisited", RunBiomePickUnvisitedTest::Flags)
bool FRunBiomePickUnvisitedTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomePickUnvisitedTest;
	TArray<const ULevelBiome*> Biomes;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Biomes.Add(NewObject<ULevelBiome>());
	}
	const FRunLevel Level = MakeLevel(Biomes);
	const TArray<const ULevelBiome*> Visited = {Biomes[0], Biomes[2]};
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FRandomStream Stream(Seed);
		const TArray<const ULevelBiome*> Picked = RunLevels::PickUnvisited(Level, 3, Visited, Stream);
		if (!TestEqual(TEXT("A biome slot per exit"), Picked.Num(), 3))
		{
			return false;
		}
		TestTrue(TEXT("The main exit picks first"), Picked[0] == Biomes[1] || Picked[0] == Biomes[3]);
		TestTrue(TEXT("Both unvisited biomes, once each"), Picked.Contains(Biomes[1]) && Picked.Contains(Biomes[3]) && Picked[0] != Picked[1]);
		TestTrue(TEXT("The third exit has none (a broken lift)"), Picked[2] == nullptr);
		FRandomStream Again(Seed);
		TestTrue(TEXT("The same pick from the same seed"), RunLevels::PickUnvisited(Level, 3, Visited, Again) == Picked);
	}
	FRandomStream Stream(1);
	const TArray<const ULevelBiome*> AllVisited = RunLevels::PickUnvisited(Level, 2, Biomes, Stream);
	TestTrue(TEXT("All visited: every exit broken"), AllVisited.Num() == 2 && AllVisited[0] == nullptr && AllVisited[1] == nullptr);
	return true;
}

#endif

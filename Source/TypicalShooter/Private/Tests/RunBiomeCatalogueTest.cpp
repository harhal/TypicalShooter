// Tests for the run's biome catalogue: 12 biomes in three tiers, their room styles, the run's level pools (RunBiomes R1, R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "Run/RunBiomeCatalogue.h"
#include "Run/RunDefinition.h"

namespace RunBiomeCatalogueTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using namespace RunBiomeCatalogue;

	int32 CountStyles(const EStyleKind Kind)
	{
		return GetStyles().FilterByPredicate([Kind](const FStyle& Style) { return Style.Kind == Kind; }).Num();
	}

	bool IsKind(const FStyle* Style, const EStyleKind Kind)
	{
		return Style && Style->Kind == Kind;
	}

	/** Every biome's styles resolve, with enough arenas of each size (RunBiomes R1). */
	void CheckBiomeStyles(FAutomationTestBase& Test, const FBiome& Biome, TSet<const FStyle*>& Used)
	{
		const FBiomeStyles Styles = GetBiomeStyles(Biome);
		Test.TestTrue(Biome.Name + TEXT(": corridor"), IsKind(Styles.Corridor, EStyleKind::Corridor));
		Test.TestTrue(Biome.Name + TEXT(": elevator"), IsKind(Styles.Elevator, EStyleKind::Elevator));
		Test.TestTrue(Biome.Name + TEXT(": shop"), IsKind(Styles.Shop, EStyleKind::Shop));
		Test.TestTrue(Biome.Name + TEXT(": reward room"), IsKind(Styles.RewardRoom, EStyleKind::RewardRoom));
		Test.TestTrue(Biome.Name + TEXT(": >= 2 big arenas"), Styles.BigArenas.Num() >= 2);
		Test.TestTrue(Biome.Name + TEXT(": >= 2 small arenas"), Styles.SmallArenas.Num() >= 2);
		TSet<const FStyle*> Own = {Styles.Corridor, Styles.Elevator, Styles.Shop, Styles.RewardRoom};
		for (const TPair<const FStyle*, float>& Arena : Styles.BigArenas)
		{
			Test.TestTrue(Biome.Name + TEXT(": big arena kind"), IsKind(Arena.Key, EStyleKind::BigArena));
			Test.TestEqual(Biome.Name + TEXT(": big arena weight"), Arena.Value, Arena.Key && Arena.Key->bSignature ? SignatureWeight : 1.f);
			Own.Add(Arena.Key);
		}
		for (const TPair<const FStyle*, float>& Arena : Styles.SmallArenas)
		{
			Test.TestTrue(Biome.Name + TEXT(": small arena kind"), IsKind(Arena.Key, EStyleKind::SmallArena));
			Own.Add(Arena.Key);
		}
		for (const FStyle* Style : Own)
		{
			Test.TestTrue(Biome.Name + TEXT(": styles of its tier"), Style && Style->Tier == Biome.Tier);
		}
		Used.Append(Own);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeCatalogueTest, "TypicalShooter.RunBiomes.Catalogue", RunBiomeCatalogueTest::Flags)
bool FRunBiomeCatalogueTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeCatalogueTest;
	TestEqual(TEXT("12 biomes"), GetBiomes().Num(), 12);
	TSet<FString> BiomeNames;
	for (int32 Tier = 1; Tier <= TierCount; ++Tier)
	{
		TestEqual(FString::Printf(TEXT("4 biomes in tier %d"), Tier),
			GetBiomes().FilterByPredicate([Tier](const FBiome& Biome) { return Biome.Tier == Tier; }).Num(), 4);
	}
	// 11 corridors of the new biomes + the slums', 24 + 6 big, 12 + 5 small arenas, a shop / reward room / lift per tier.
	TestEqual(TEXT("corridors"), CountStyles(EStyleKind::Corridor), 12);
	TestEqual(TEXT("big arenas (+ the finale's)"), CountStyles(EStyleKind::BigArena), 31);
	TestEqual(TEXT("small arenas"), CountStyles(EStyleKind::SmallArena), 17);
	TestEqual(TEXT("shops"), CountStyles(EStyleKind::Shop), 3);
	TestEqual(TEXT("reward rooms"), CountStyles(EStyleKind::RewardRoom), 3);
	TestEqual(TEXT("elevators (+ the finale's)"), CountStyles(EStyleKind::Elevator), 4);
	TSet<FString> StyleNames;
	for (const FStyle& Style : GetStyles())
	{
		const FString Key = FString::Printf(TEXT("%d/%s"), static_cast<int32>(Style.Kind), *Style.Name);
		TestFalse(TEXT("style names unique per kind: ") + Key, StyleNames.Contains(Key));
		StyleNames.Add(Key);
		TestTrue(Style.Name + TEXT(": a tier"), Style.Tier >= 1 && Style.Tier <= FinaleTier);
	}
	TSet<const FStyle*> Used;
	for (const FBiome& Biome : GetBiomes())
	{
		TestFalse(TEXT("biome names unique: ") + Biome.Name, BiomeNames.Contains(Biome.Name));
		BiomeNames.Add(Biome.Name);
		CheckBiomeStyles(*this, Biome, Used);
	}
	// The finale: its big arena and its lift, nothing else (RunBiomes R10).
	const FBiome& Finale = GetFinale();
	TestEqual(TEXT("finale tier"), Finale.Tier, FinaleTier);
	const FBiomeStyles FinaleStyles = GetBiomeStyles(Finale);
	TestTrue(TEXT("finale lift"), IsKind(FinaleStyles.Elevator, EStyleKind::Elevator) && FinaleStyles.Elevator->Tier == FinaleTier);
	TestTrue(TEXT("finale: no corridor, shop, reward room"), !FinaleStyles.Corridor && !FinaleStyles.Shop && !FinaleStyles.RewardRoom);
	TestTrue(TEXT("finale: one big arena of its own"), FinaleStyles.BigArenas.Num() == 1 && IsKind(FinaleStyles.BigArenas[0].Key, EStyleKind::BigArena)
		&& FinaleStyles.BigArenas[0].Key->Tier == FinaleTier);
	TestEqual(TEXT("finale: no small arenas"), FinaleStyles.SmallArenas.Num(), 0);
	Used.Append({FinaleStyles.Elevator, FinaleStyles.BigArenas.IsEmpty() ? nullptr : FinaleStyles.BigArenas[0].Key});
	for (const FStyle& Style : GetStyles())
	{
		TestTrue(Style.Name + TEXT(" is used by a biome"), Used.Contains(&Style));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeLevelPoolsTest, "TypicalShooter.RunBiomes.LevelPools", RunBiomeCatalogueTest::Flags)
bool FRunBiomeLevelPoolsTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeCatalogue;
	TMap<FString, const ULevelBiome*> Assets;
	for (const FBiome& Biome : GetBiomes())
	{
		Assets.Add(Biome.Name, NewObject<ULevelBiome>());
	}
	const ULevelLayoutProfile* Profile = NewObject<ULevelLayoutProfile>();
	const TArray<FRunLevel> Levels = MakeLevels([&Assets](const FBiome& Biome) { return Assets.FindRef(Biome.Name); }, Profile);
	if (!TestEqual(TEXT("6 levels"), Levels.Num(), 6))
	{
		return false;
	}
	const TArray<int32> ExpectedLevels = {1, 10, 20, 30, 40, 50};
	// Level 1: the street; 2-3: the corporation; 4: both; 5-6: the depth.
	const TArray<TArray<int32>> ExpectedTiers = {{1}, {2}, {2}, {2, 3}, {3}, {3}};
	for (int32 Index = 0; Index < Levels.Num(); ++Index)
	{
		const FRunLevel& Level = Levels[Index];
		TestEqual(FString::Printf(TEXT("level %d: level"), Index + 1), Level.Level, ExpectedLevels[Index]);
		TestEqual(FString::Printf(TEXT("level %d: profile"), Index + 1), Level.LayoutProfile.Get(), Profile);
		TestEqual(FString::Printf(TEXT("level %d: biomes"), Index + 1), Level.Biomes.Num(), 4 * ExpectedTiers[Index].Num());
		for (const FBiome& Biome : GetBiomes())
		{
			const FRunBiomeEntry* Entry = Level.Biomes.FindByPredicate([&](const FRunBiomeEntry& It) { return It.Biome == Assets[Biome.Name]; });
			const bool bExpected = ExpectedTiers[Index].Contains(Biome.Tier);
			TestEqual(FString::Printf(TEXT("level %d has %s"), Index + 1, *Biome.Name), Entry != nullptr, bExpected);
			TestTrue(FString::Printf(TEXT("level %d: weight 1"), Index + 1), !Entry || Entry->Weight == 1.f);
		}
	}
	return true;
}

#endif

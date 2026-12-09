// Tests for rolling shop prices (LevelStructures R9): units and kinds within the range, every kind at least one unit.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shop/LevelShopBiome.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopPriceRollTest, "TypicalShooter.Shop.PriceRoll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShopPriceRollTest::RunTest(const FString& Parameters)
{
	const FShopPriceRange Range(3, 6, 2);
	TSet<EJunkKind> Seen;
	TSet<int32> KindCounts;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<FJunkAmount> Price = ShopPrices::Roll(Range, Random);
		const FString Where = FString::Printf(TEXT("Seed %d"), Seed);
		int32 Units = 0;
		TSet<EJunkKind> Kinds;
		for (const FJunkAmount& Amount : Price)
		{
			TestTrue(Where + TEXT(": every kind at least one"), Amount.Count >= 1);
			TestFalse(Where + TEXT(": kinds do not repeat"), Kinds.Contains(Amount.Kind));
			Kinds.Add(Amount.Kind);
			Seen.Add(Amount.Kind);
			Units += Amount.Count;
		}
		TestTrue(Where + TEXT(": units within the range"), Units >= Range.MinUnits && Units <= Range.MaxUnits);
		TestTrue(Where + TEXT(": 1 to MaxKinds kinds"), Kinds.Num() >= 1 && Kinds.Num() <= Range.MaxKinds);
		KindCounts.Add(Kinds.Num());
		FRandomStream Again(Seed);
		TestEqual(Where + TEXT(": the same seed, the same price"), ShopPrices::Roll(Range, Again).Num(), Price.Num());
	}
	TestEqual(TEXT("Every kind turns up"), Seen.Num(), 3);
	TestEqual(TEXT("One and two kind prices"), KindCounts.Num(), 2);
	FRandomStream Random(1);
	const TArray<FJunkAmount> One = ShopPrices::Roll(FShopPriceRange(1, 1, 3), Random);
	TestTrue(TEXT("One unit, one kind"), One.Num() == 1 && One[0].Count == 1);
	return true;
}

#endif

// Tests for rolling shop prices (LevelStructures R9): units and kinds within the range, every kind at least one unit.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "Shop/ShopPrices.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopPriceRollTest, "TypicalShooter.Shop.PriceRoll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShopPriceRollTest::RunTest(const FString& Parameters)
{
	const FShopPriceRange Range(3, 6, 2);
	const TArray<FJunkKindOdds> Odds{{ItemTags::Item_Kind_Chrome, 5.f, false}, {ItemTags::Item_Kind_Bone, 1.f, false}, {ItemTags::Item_Kind_Ichor, 0.f, false}, {ItemTags::Item_Kind_Soul, 1.f, true}};
	TMap<FGameplayTag, int32> Prices;
	TSet<FGameplayTag> Seen;
	TSet<int32> KindCounts;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<FJunkAmount> Price = ShopPrices::Roll(Range, Odds, Random);
		const FString Where = FString::Printf(TEXT("Seed %d"), Seed);
		int32 Units = 0;
		TSet<FGameplayTag> Kinds;
		for (const FJunkAmount& Amount : Price)
		{
			TestTrue(Where + TEXT(": every kind at least one"), Amount.Count >= 1);
			TestFalse(Where + TEXT(": kinds do not repeat"), Kinds.Contains(Amount.Kind));
			Kinds.Add(Amount.Kind);
			Seen.Add(Amount.Kind);
			Units += Amount.Count;
			++Prices.FindOrAdd(Amount.Kind);
			TestTrue(Where + TEXT(": a rare kind once at most, not alone"), Amount.Kind != ItemTags::Item_Kind_Soul || (Amount.Count == 1 && Price.Num() > 1));
		}
		TestTrue(Where + TEXT(": units within the range"), Units >= Range.MinUnits && Units <= Range.MaxUnits);
		TestTrue(Where + TEXT(": 1 to MaxKinds kinds"), Kinds.Num() >= 1 && Kinds.Num() <= Range.MaxKinds);
		KindCounts.Add(Kinds.Num());
		FRandomStream Again(Seed);
		TestEqual(Where + TEXT(": the same seed, the same price"), ShopPrices::Roll(Range, Odds, Again).Num(), Price.Num());
	}
	TestTrue(TEXT("Every kind with a weight turns up"), Seen.Num() == 3 && !Seen.Contains(ItemTags::Item_Kind_Ichor));
	TestTrue(TEXT("More often with a bigger weight"), Prices.FindRef(ItemTags::Item_Kind_Chrome) > Prices.FindRef(ItemTags::Item_Kind_Bone));
	TestEqual(TEXT("One and two kind prices"), KindCounts.Num(), 2);
	FRandomStream Random(1);
	const TArray<FJunkAmount> One = ShopPrices::Roll(FShopPriceRange(1, 1, 3), Odds, Random);
	TestTrue(TEXT("One unit, one kind"), One.Num() == 1 && One[0].Count == 1);
	TestTrue(TEXT("Nothing but rare kinds: no price"), ShopPrices::Roll(Range, TArray<FJunkKindOdds>{{ItemTags::Item_Kind_Soul, 1.f, true}}, Random).IsEmpty());
	return true;
}

#endif

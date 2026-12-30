// Tests for junk in loot tables (LevelStructures R7): JunkCount junk items of random kinds after the rolled items, from
// their own stream - the rolled items stay the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "LootTestFixture.h"
#include "Items/GameItemSettings.h"
#include "Loot/LootTable.h"
#include "Shop/JunkItems.h"

namespace LootTableJunkTest
{
	int32 CountJunk(const TArray<FInventoryItemManifest>& Items)
	{
		return Items.FilterByPredicate([](const FInventoryItemManifest& Item) { return ItemTags::Has(Item, ItemTags::Item_Kind_Junk); }).Num();
	}

	ULootTable* MakeTable()
	{
		ULootTable* Table = NewObject<ULootTable>();
		Table->ItemCount = FLootIntRange(2, 2);
		FLootTemplateEntry& Entry = Table->Templates.AddDefaulted_GetRef();
		Entry.Template = LootTestFixture::MakeTemplate(EPowerItemType::Connector, {}, true);
		return Table;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootTableJunkTest, "TypicalShooter.Loot.Table.Junk", LootTestFixture::Flags)
bool FLootTableJunkTest::RunTest(const FString& Parameters)
{
	using namespace LootTableJunkTest;
	ULootTable* Table = MakeTable();
	TestEqual(TEXT("No junk by default"), CountJunk(Table->Roll(1, 5)), 0);
	const TArray<FInventoryItemManifest> Plain = Table->Roll(1, 5);

	Table->JunkCount = FLootIntRange(1, 3);
	const TArray<FJunkKindOdds> AllKinds = GameItems::GetJunkOdds();
	TSet<FGameplayTag> Kinds;
	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		const TArray<FInventoryItemManifest> Items = Table->Roll(1, Seed);
		const int32 Junk = CountJunk(Items);
		TestTrue(FString::Printf(TEXT("Seed %d: junk within the range"), Seed), Junk >= 1 && Junk <= 3);
		TestEqual(FString::Printf(TEXT("Seed %d: the items plus the junk"), Seed), Items.Num(), 2 + Junk);
		for (int32 Index = 2; Index < Items.Num(); ++Index)
		{
			const FJunkKindOdds* Odds = AllKinds.FindByPredicate([&](const FJunkKindOdds& Each) { return ItemTags::Has(Items[Index], Each.Kind); });
			if (TestNotNull(FString::Printf(TEXT("Seed %d: junk after the items"), Seed), Odds))
			{
				Kinds.Add(Odds->Kind);
			}
		}
		TestEqual(FString::Printf(TEXT("Seed %d: the same seed, the same junk"), Seed), CountJunk(Table->Roll(1, Seed)), Junk);
	}
	TestEqual(TEXT("Every kind turns up"), Kinds.Num(), AllKinds.Num());
	const TArray<FInventoryItemManifest> WithJunk = Table->Roll(1, 5);
	TestTrue(TEXT("Junk does not change the rolled items"), WithJunk.Num() >= 2 && WithJunk[0].Fragments.Num() == Plain[0].Fragments.Num()
		&& LootTestFixture::OriginOf(WithJunk[1])->Seed == LootTestFixture::OriginOf(Plain[1])->Seed);
	return true;
}

#endif

// Tests for junk in loot tables (LevelStructures R7): JunkCount junk items of random kinds after the rolled items, from
// their own stream - the rolled items stay the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LootTestFixture.h"
#include "Loot/LootTable.h"
#include "Shop/JunkItems.h"

namespace LootTableJunkTest
{
	int32 CountJunk(const TArray<FInventoryItemManifest>& Items)
	{
		return Items.FilterByPredicate([](const FInventoryItemManifest& Item) { return Item.GetFragmentOfType<FJunk_ItemFragment>() != nullptr; }).Num();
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
	TSet<EJunkKind> Kinds;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		const TArray<FInventoryItemManifest> Items = Table->Roll(1, Seed);
		const int32 Junk = CountJunk(Items);
		TestTrue(FString::Printf(TEXT("Seed %d: junk within the range"), Seed), Junk >= 1 && Junk <= 3);
		TestEqual(FString::Printf(TEXT("Seed %d: the items plus the junk"), Seed), Items.Num(), 2 + Junk);
		for (int32 Index = 2; Index < Items.Num(); ++Index)
		{
			const FJunk_ItemFragment* Fragment = Items[Index].GetFragmentOfType<FJunk_ItemFragment>();
			if (TestNotNull(FString::Printf(TEXT("Seed %d: junk after the items"), Seed), Fragment))
			{
				Kinds.Add(Fragment->Kind);
			}
		}
		TestEqual(FString::Printf(TEXT("Seed %d: the same seed, the same junk"), Seed), CountJunk(Table->Roll(1, Seed)), Junk);
	}
	TestEqual(TEXT("All three kinds turn up"), Kinds.Num(), JunkItems::KindCount);
	const TArray<FInventoryItemManifest> WithJunk = Table->Roll(1, 5);
	TestTrue(TEXT("Junk does not change the rolled items"), WithJunk.Num() >= 2 && WithJunk[0].Fragments.Num() == Plain[0].Fragments.Num()
		&& LootTestFixture::OriginOf(WithJunk[1])->Seed == LootTestFixture::OriginOf(Plain[1])->Seed);
	return true;
}

#endif

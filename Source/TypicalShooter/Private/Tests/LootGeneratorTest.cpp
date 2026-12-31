// Tests for LootGenerator: the origin of an item (LootGeneration R8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LootTestFixture.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootTags.h"
#include "Random/WeightedRandom.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootRandomPickWeightedTest, "TypicalShooter.Loot.Random.PickWeighted", LootTestFixture::Flags)
bool FLootRandomPickWeightedTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(5);
	TestEqual(TEXT("Empty weights pick nothing"), WeightedRandom::PickIndex(Stream, {}), INDEX_NONE);
	TestEqual(TEXT("Zero / negative weights pick nothing"), WeightedRandom::PickIndex(Stream, {0.f, -2.f}), INDEX_NONE);

	int32 Counts[3] = {};
	for (int32 Index = 0; Index < 4000; ++Index)
	{
		const int32 Picked = WeightedRandom::PickIndex(Stream, {3.f, 0.f, 1.f});
		if (!TestTrue(TEXT("Picked index is valid"), Picked >= 0 && Picked < 3))
		{
			return false;
		}
		++Counts[Picked];
	}
	TestEqual(TEXT("Zero weight never wins"), Counts[1], 0);
	TestTrue(FString::Printf(TEXT("Weights 3:1 give ~75%% (%d of 4000)"), Counts[0]), Counts[0] > 2800 && Counts[0] < 3200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootGeneratorOriginTest, "TypicalShooter.Loot.Generator.Origin", LootTestFixture::Flags)
bool FLootGeneratorOriginTest::RunTest(const FString& Parameters)
{
	using namespace LootTestFixture;
	UItemDefinition* Item = MakeItem();
	const ULootModifier* Attack = MakeModifier(2, LootTags::Loot_Modifier_Attack);
	const ULootModifier* Character = MakeModifier(1, LootTags::Loot_Modifier_Character);
	AddToPool(*Item, Attack);
	AddToPool(*Item, Character);
	const ULootRarity* Rarity = MakeRarity({{2, LootTags::Loot_Modifier_Attack}, {1, LootTags::Loot_Modifier_Character}});

	const FInventoryItemManifest Manifest = LootGenerator::Generate(*Item, {250, 77, Rarity});
	const FLootOrigin_ItemFragment* Origin = OriginOf(Manifest);
	if (!TestNotNull(TEXT("Generated item has an origin fragment"), Origin))
	{
		return false;
	}
	TestEqual(TEXT("Origin keeps the asset"), Origin->Item.Get(), static_cast<const UItemDefinition*>(Item));
	TestEqual(TEXT("Origin keeps the clamped level"), Origin->Level, 100);
	TestEqual(TEXT("Origin keeps the seed"), Origin->Seed, 77);
	TestEqual(TEXT("Origin keeps the rarity"), Origin->Rarity.Get(), Rarity);
	TestEqual(TEXT("Origin keeps the modifiers in slot order"), Origin->Modifiers, TArray<TObjectPtr<const ULootModifier>>{Attack, Character});
	return true;
}

#endif

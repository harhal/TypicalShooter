// The rarity modifiers of the items given as loot (ItemUpgrades R30): rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemBuild/ItemBuildText.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootModifier.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootRarity.h"
#include "Loot/LootTable.h"
#include "Loot/LootVarietyFragment.h"

namespace LootModifierContentTest
{
	/** Calls Check once for every item and rarity a loot table can give together. */
	void ForEachLoot(TFunctionRef<void(const UItemDefinition&, const ULootRarity&)> Check)
	{
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssetsByClass(ULootTable::StaticClass()->GetClassPathName(), Assets);
		TSet<TPair<const UItemDefinition*, const ULootRarity*>> Seen;
		for (const FAssetData& Asset : Assets)
		{
			const ULootTable* Table = CastChecked<ULootTable>(Asset.GetAsset());
			for (const FLootItemEntry& Item : Table->Items)
			{
				for (const FLootRarityEntry& Rarity : Table->Rarities)
				{
					bool bKnown = !Item.Item || !Rarity.Rarity;
					if (!bKnown)
					{
						Seen.Add({ Item.Item.Get(), Rarity.Rarity.Get() }, &bKnown);
					}
					if (!bKnown)
					{
						Check(*Item.Item, *Rarity.Rarity);
					}
				}
			}
		}
	}

	bool ChangesSomething(const FItemContribution& Given, const FItemBuild_ItemFragment& Build)
	{
		return !Given.Traits.Added.IsEmpty() || !Given.Traits.Removed.IsEmpty() || !Given.Replacements.IsEmpty()
			|| Given.Changes.ContainsByPredicate([&Build](const FItemPropertyChange& Change) { return Build.FindProperty(Change.Property) != nullptr; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootModifierContentSlotsTest, "TypicalShooter.Loot.Content.EveryRarityFindsItsModifiers", ItemBuildFixture::Flags)
bool FLootModifierContentSlotsTest::RunTest(const FString& Parameters)
{
	LootModifierContentTest::ForEachLoot([this](const UItemDefinition& Item, const ULootRarity& Rarity)
	{
		if (!Item.Manifest.GetFragmentOfType<FLootVariety_ItemFragment>()) // a fuse: all copies are the same
		{
			const FInventoryItemManifest Made = LootGenerator::Generate(Item, { 1, 0, &Rarity });
			TestNull(Item.GetName() + TEXT(" does not pretend to have a rarity"), Made.GetFragmentOfType<FLootOrigin_ItemFragment>()->Rarity.Get());
			return;
		}
		for (int32 Seed = 0; Seed < 10; ++Seed)
		{
			const FInventoryItemManifest Made = LootGenerator::Generate(Item, { 1, Seed, &Rarity });
			const FLootOrigin_ItemFragment* Origin = Made.GetFragmentOfType<FLootOrigin_ItemFragment>();
			const int32 Count = Origin ? Origin->Modifiers.Num() : 0;
			if (Count != Rarity.Slots.Num())
			{
				AddError(FString::Printf(TEXT("%s of %s has %d modifiers of %d"), *Item.GetName(), *Rarity.GetName(), Count, Rarity.Slots.Num()));
				break;
			}
			const FInfo_ItemFragment* Info = Made.GetFragmentOfType<FInfo_ItemFragment>();
			const FItemBuild_ItemFragment* Build = Made.GetFragmentOfType<FItemBuild_ItemFragment>();
			const FString Text = Info && Build ? ItemBuildText::Describe(Info->Description, *Build).ToString() : FString();
			TestFalse(FString::Printf(TEXT("%s: every number of the text is known: %s"), *Item.GetName(), *Text), Text.IsEmpty() || Text.Contains(TEXT("{")));
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootModifierContentWorkTest, "TypicalShooter.Loot.Content.ModifiersWorkOnTheItem", ItemBuildFixture::Flags)
bool FLootModifierContentWorkTest::RunTest(const FString& Parameters)
{
	using namespace LootModifierContentTest;
	ForEachLoot([this](const UItemDefinition& Item, const ULootRarity& Rarity)
	{
		for (int32 Seed = 0; Seed < 10; ++Seed)
		{
			const FInventoryItemManifest Made = LootGenerator::Generate(Item, { 1, Seed, &Rarity });
			const FItemBuild_ItemFragment* Build = Made.GetFragmentOfType<FItemBuild_ItemFragment>();
			const FLootOrigin_ItemFragment* Origin = Made.GetFragmentOfType<FLootOrigin_ItemFragment>();
			if (!Build || !Origin)
			{
				continue;
			}
			for (const ULootModifier* Modifier : Origin->Modifiers)
			{
				const FString Pair = Modifier->GetName() + TEXT(" on ") + Item.GetName();
				for (const FItemBaseRule& Rule : Modifier->Addition.Rules)
				{
					TestTrue(Pair + TEXT(": its rule changes what the item has"), ChangesSomething(Rule.Contribution, *Build));
					TestTrue(Pair + TEXT(": its rule counts what the item has"), !Rule.PerProperty.IsValid() || Build->FindProperty(Rule.PerProperty));
				}
				for (const FItemUpgradeContribution& Given : Modifier->Addition.Contributions)
				{
					TestTrue(Pair + TEXT(": given in a role of the item"), Given.Roles.HasAnyExact(Build->Roles));
				}
			}
		}
	});
	return true;
}

#endif

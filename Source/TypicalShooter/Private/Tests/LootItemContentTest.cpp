// The item assets given as loot (ItemUpgrades R26, R29): rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootTable.h"
#include "Loot/LootVarietyFragment.h"

namespace LootItemContentTest
{
	bool HasNumber(const FItemContribution& Given, const FGameplayTag& Property)
	{
		return Given.Changes.ContainsByPredicate([&Property](const FItemPropertyChange& Change) { return Change.Property == Property && Change.Value != 0.f; });
	}

	bool HasNumber(const FItemBuild_ItemFragment& Build, const FGameplayTag& Property)
	{
		const FItemOwnProperty* Own = Build.FindProperty(Property);
		return (Own && Own->Value != 0.f)
			|| Build.Contributions.ContainsByPredicate([&Property](const FItemUpgradeContribution& Given) { return HasNumber(Given, Property); })
			|| Build.Rules.ContainsByPredicate([&Property](const FItemBaseRule& Rule) { return HasNumber(Rule.Contribution, Property); });
	}

	template <typename T>
	TArray<const T*> LoadAll()
	{
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssetsByClass(T::StaticClass()->GetClassPathName(), Assets);
		TArray<const T*> Loaded;
		for (const FAssetData& Asset : Assets)
		{
			Loaded.Add(CastChecked<T>(Asset.GetAsset()));
		}
		return Loaded;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemContentVarietyTest, "TypicalShooter.Loot.Content.VarietyIsAboutTheItem", ItemBuildFixture::Flags)
bool FLootItemContentVarietyTest::RunTest(const FString& Parameters)
{
	using namespace LootItemContentTest;
	for (const UItemDefinition* Definition : LoadAll<UItemDefinition>())
	{
		const FLootVariety_ItemFragment* Variety = Definition->Manifest.GetFragmentOfType<FLootVariety_ItemFragment>();
		const FItemBuild_ItemFragment* Build = Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>();
		if (!Variety || !TestNotNull(Definition->GetName() + TEXT(" varies something"), Build))
		{
			continue;
		}
		for (const FLootPropertyVariety& Number : Variety->Numbers)
		{
			TestTrue(Definition->GetName() + TEXT(" has the number ") + Number.Property.ToString(), HasNumber(*Build, Number.Property));
			TestTrue(Definition->GetName() + TEXT(" never loses it"), FMath::Min(Number.Share.Min, Number.Share.Max) > 0.f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemContentSlotsTest, "TypicalShooter.Loot.Content.SomethingForEverySlot", ItemBuildFixture::Flags)
bool FLootItemContentSlotsTest::RunTest(const FString& Parameters)
{
	using namespace LootItemContentTest;
	FGameplayTagContainer Found;
	FGameplayTagContainer Wanted;
	for (const ULootTable* Table : LoadAll<ULootTable>())
	{
		for (const FLootTemplateEntry& Entry : Table->Templates)
		{
			const FItemBuild_ItemFragment* Build = Entry.Template ? Entry.Template->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
			if (TestNotNull(FString::Printf(TEXT("%s gives items that fit the slots: %s"), *Table->GetName(), *GetNameSafe(Entry.Template)), Build))
			{
				TestNotNull(Entry.Template->GetName() + TEXT(": no two copies are the same"), Entry.Template->Manifest.GetFragmentOfType<FLootVariety_ItemFragment>());
				Found.AppendTags(Build->Roles);
				for (const FItemPort& Port : Build->Ports)
				{
					Wanted.AddTag(Port.Role);
				}
			}
		}
	}
	for (const FInventorySlot& Slot : GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous()->Slots)
	{
		Wanted.AddTag(Slot.Role);
	}
	for (const FGameplayTag& Role : Wanted)
	{
		TestTrue(TEXT("The loot has something for ") + Role.ToString(), Found.HasTagExact(Role));
	}
	return true;
}

#endif

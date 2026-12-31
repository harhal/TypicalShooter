// The item assets given as loot (ItemUpgrades R26, R29, IchorAndBomb R26): rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemBuild/CellOutage.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemContentFuseTest, "TypicalShooter.Loot.Content.FuseIsFound", ItemBuildFixture::Flags)
bool FLootItemContentFuseTest::RunTest(const FString& Parameters)
{
	int32 NumFound = 0;
	for (const ULootTable* Table : LootItemContentTest::LoadAll<ULootTable>())
	{
		for (const FLootItemEntry& Entry : Table->Items)
		{
			if (const FFuse_ItemFragment* Fuse = Entry.Item ? Entry.Item->Manifest.GetFragmentOfType<FFuse_ItemFragment>() : nullptr)
			{
				++NumFound;
				TestTrue(TEXT("It protects the cells around it, not only its own"), Fuse->Radius > 0);
				const FTags_ItemFragment* Tags = Entry.Item->Manifest.GetFragmentOfType<FTags_ItemFragment>();
				TestTrue(TEXT("Its cell has a look on the map"), Tags && !Tags->Tags.IsEmpty() && GetDefault<UItemBuildSettings>()->FindLook(Tags->Tags.First()));
			}
		}
	}
	TestTrue(TEXT("Fuses are found as loot"), NumFound > 0);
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
		for (const FLootItemEntry& Entry : Table->Items)
		{
			if (Entry.Item && Entry.Item->Manifest.GetFragmentOfType<FFuse_ItemFragment>()) // works in any cell, all copies are the same
			{
				continue;
			}
			const FItemBuild_ItemFragment* Build = Entry.Item ? Entry.Item->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
			if (TestNotNull(FString::Printf(TEXT("%s gives items that fit the slots: %s"), *Table->GetName(), *GetNameSafe(Entry.Item)), Build))
			{
				TestNotNull(Entry.Item->GetName() + TEXT(": no two copies are the same"), Entry.Item->Manifest.GetFragmentOfType<FLootVariety_ItemFragment>());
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

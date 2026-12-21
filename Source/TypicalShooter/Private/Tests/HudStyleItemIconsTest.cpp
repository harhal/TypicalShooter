// Tests for the pixel item icons (Docs/Features/HudStyle.md R6): every icon texture in /Game/Items/Icons is crisp (nearest
// filter, no mips), and no item of the starting set, the game's item definitions, the level containers or the loot
// templates keeps the T_UE_Logo_M placeholder (icons are set by hand on new items).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "StructUtils/InstancedStruct.h"
#include "ItemsContainer.h"
#include "Loot/LootItemTemplate.h"
#include "Items/ItemDefinition.h"
#include "Tests/StartingItemsTestContent.h"

namespace HudStyleItemIconsTest
{
	/** The level whose containers hold hand-made test items. */
	const TCHAR* LevelPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson.Lvl_FirstPerson");

	/** Every asset of Class under Folder (recursive). */
	TArray<FAssetData> GetAssets(const TCHAR* Folder, const UClass* Class)
	{
		TArray<FAssetData> Assets;
		FARFilter Filter;
		Filter.PackagePaths.Add(Folder);
		Filter.bRecursivePaths = true;
		Filter.ClassPaths.Add(Class->GetClassPathName());
		FAssetRegistryModule::GetRegistry().GetAssets(Filter, Assets);
		return Assets;
	}

	bool IsPlaceholder(const UTexture2D* Icon)
	{
		return !Icon || Icon->GetName() == TEXT("T_UE_Logo_M");
	}

	/** Every item with an info fragment has a real icon. */
	void CheckManifest(FAutomationTestBase& Test, const FInventoryItemManifest& Manifest, const FString& Where)
	{
		if (const FInfo_ItemFragment* Info = Manifest.GetFragmentOfType<FInfo_ItemFragment>())
		{
			Test.TestFalse(FString::Printf(TEXT("%s: %s has an icon"), *Where, *Info->DisplayName.ToString()), IsPlaceholder(Info->Icon));
		}
	}

	void CheckContainerManifests(FAutomationTestBase& Test, const TArray<FInstancedStruct>& Entries, const FString& Where)
	{
		for (const FInstancedStruct& Entry : Entries)
		{
			if (const FInventoryItemManifest* Manifest = Entry.GetPtr<FInventoryItemManifest>())
			{
				CheckManifest(Test, *Manifest, Where);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleItemIconsTest, "TypicalShooter.HudStyle.ItemIcons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleItemIconsTest::RunTest(const FString& Parameters)
{
	using namespace HudStyleItemIconsTest;
	const TArray<FAssetData> Icons = GetAssets(TEXT("/Game/Items/Icons"), UTexture2D::StaticClass());
	TestFalse(TEXT("Icons found"), Icons.IsEmpty());
	for (const FAssetData& Asset : Icons)
	{
		if (const UTexture2D* Icon = Cast<UTexture2D>(Asset.GetAsset()))
		{
			TestEqual(Icon->GetName() + TEXT(": nearest"), Icon->Filter.GetValue(), TF_Nearest);
			TestEqual(Icon->GetName() + TEXT(": no mips"), Icon->MipGenSettings.GetValue(), TMGS_NoMipmaps);
		}
	}

	const TArray<FStartingInventoryItem> StartingItems = StartingItemsTest::Get();
	TestFalse(TEXT("BP_FirstPersonCharacter has starting items"), StartingItems.IsEmpty());
	for (const FStartingInventoryItem& Item : StartingItems)
	{
		CheckManifest(*this, Item.Manifest, TEXT("BP_FirstPersonCharacter"));
	}
	const TArray<FAssetData> Definitions = GetAssets(TEXT("/Game/Items/Definitions"), UItemDefinition::StaticClass());
	TestFalse(TEXT("Item definitions found"), Definitions.IsEmpty());
	for (const FAssetData& Asset : Definitions)
	{
		if (const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset()))
		{
			CheckManifest(*this, Definition->Manifest, Definition->GetName());
		}
	}

	const TArray<FAssetData> Templates = GetAssets(TEXT("/Game/Items/LootTemplates"), ULootItemTemplate::StaticClass());
	TestFalse(TEXT("Loot templates found"), Templates.IsEmpty());
	for (const FAssetData& Template : Templates)
	{
		const ULootItemTemplate* Loot = Cast<ULootItemTemplate>(Template.GetAsset());
		const FString Name = Template.AssetName.ToString();
		if (TestNotNull(FString::Printf(TEXT("%s loads"), *Name), Loot))
		{
			TestFalse(FString::Printf(TEXT("%s: default icon"), *Name), IsPlaceholder(Loot->DefaultIcon));
		}
	}

	if (const UWorld* Level = LoadObject<UWorld>(nullptr, LevelPath))
	{
		int32 Containers = 0;
		for (const AActor* Actor : Level->PersistentLevel->Actors)
		{
			if (const AItemsContainer* Container = Cast<AItemsContainer>(Actor))
			{
				++Containers;
				CheckContainerManifests(*this, Container->ItemsManifest, Container->GetActorNameOrLabel());
			}
		}
		TestTrue(TEXT("The level has containers"), Containers > 0);
	}
	return true;
}

#endif

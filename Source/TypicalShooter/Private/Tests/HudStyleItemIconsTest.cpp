// Tests for the pixel item icons (Docs/Features/HudStyle.md R6): name -> icon table, imported icons are crisp, and no
// item of the starting loadout, the level containers, the character / container blueprints or the loot templates keeps
// the T_UE_Logo_M placeholder (icons are set by hand on new items).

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
#include "PowerGrid/DefaultLoadout.h"
#include "TypicalShooterCharacter.h"
#include "UI/Style/ItemIcons.h"

namespace HudStyleItemIconsTest
{
	/** The level whose containers hold hand-made test items. */
	const TCHAR* LevelPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson.Lvl_FirstPerson");

	/** ATypicalShooterCharacter::StartingItems of Character (protected; read by reflection), null if absent. */
	const TArray<FStartingInventoryItem>* GetStartingItems(const UObject& Character)
	{
		const FArrayProperty* Property = CastField<FArrayProperty>(Character.GetClass()->FindPropertyByName(TEXT("StartingItems")));
		const FStructProperty* Inner = Property ? CastField<FStructProperty>(Property->Inner) : nullptr;
		if (!Inner || Inner->Struct != FStartingInventoryItem::StaticStruct())
		{
			return nullptr;
		}
		return Property->ContainerPtrToValuePtr<TArray<FStartingInventoryItem>>(&Character);
	}

	/** Every loot template under /Game/Items/LootTemplates. */
	TArray<FAssetData> GetLootTemplates()
	{
		TArray<FAssetData> Assets;
		FARFilter Filter;
		Filter.PackagePaths.Add(TEXT("/Game/Items/LootTemplates"));
		Filter.bRecursivePaths = true;
		Filter.ClassPaths.Add(ULootItemTemplate::StaticClass()->GetClassPathName());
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
	TestEqual(TEXT("Medkit"), ItemIcons::ForName(TEXT("Test Medkit")), FString(TEXT("Medkit")));
	TestEqual(TEXT("Grenade receiver before grenade"), ItemIcons::ForName(TEXT("Grenade Receiver")), FString(TEXT("GrenadeReceiver")));
	TestEqual(TEXT("Grenade"), ItemIcons::ForName(TEXT("Test Grenade")), FString(TEXT("Grenade")));
	TestEqual(TEXT("Bent conduit"), ItemIcons::ForName(TEXT("Bent Conduit")), FString(TEXT("ConduitBent")));
	TestEqual(TEXT("Conduit"), ItemIcons::ForName(TEXT("Straight Conduit")), FString(TEXT("ConduitStraight")));
	TestEqual(TEXT("Core"), ItemIcons::ForName(TEXT("Starter Core")), FString(TEXT("Core")));
	TestEqual(TEXT("Unknown"), ItemIcons::ForName(TEXT("Mystery Box")), FString());
	// Loot templates are matched by their asset path, where the words run together.
	TestEqual(TEXT("Energy converter template"), ItemIcons::ForName(TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_EnergyConverter.DA_Loot_EnergyConverter")), FString(TEXT("EnergyConverter")));
	TestEqual(TEXT("Pain converter template"), ItemIcons::ForName(TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_PainConverter.DA_Loot_PainConverter")), FString(TEXT("PainConverter")));
	TestEqual(TEXT("Soul converter template, not a soul"), ItemIcons::ForName(TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_SoulConverter.DA_Loot_SoulConverter")), FString(TEXT("SoulConverter")));

	const UTexture2D* Icon = ItemIcons::Find(TEXT("Medkit"));
	if (TestNotNull(TEXT("Medkit icon imported"), Icon))
	{
		TestEqual(TEXT("Icon: nearest"), Icon->Filter.GetValue(), TF_Nearest);
		TestEqual(TEXT("Icon: no mips"), Icon->MipGenSettings.GetValue(), TMGS_NoMipmaps);
	}

	for (const FStartingInventoryItem& Item : DefaultLoadout::MakeStartingItems())
	{
		CheckManifest(*this, Item.Manifest, TEXT("Default loadout"));
	}
	if (const UClass* Character = LoadClass<ATypicalShooterCharacter>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C")))
	{
		const TArray<FStartingInventoryItem>* StartingItems = GetStartingItems(*Character->GetDefaultObject());
		if (TestNotNull(TEXT("Character has StartingItems"), StartingItems))
		{
			for (const FStartingInventoryItem& Item : *StartingItems)
			{
				CheckManifest(*this, Item.Manifest, TEXT("BP_FirstPersonCharacter"));
			}
		}
	}

	const TArray<FAssetData> Templates = GetLootTemplates();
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

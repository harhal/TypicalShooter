// The rebirth items of the game (ItemUpgrades R25, R26): rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Items/ItemDefinition.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthContentTest, "TypicalShooter.GameLoop.Rebirth.EveryItemGivesHealth", ItemBuildFixture::Flags)
bool FGameLoopRebirthContentTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Rebirths = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (Build && Build->HasRole(ItemBuildTags::Item_Role_Rebirth))
		{
			++Rebirths;
			const FItemOwnProperty* Own = Build->FindProperty(ItemBuildTags::Item_Property_RebirthHealth);
			TestTrue(Definition->GetName() + TEXT(" has a share of the health"), Own && Own->Value > 0.f);
		}
	}
	TestTrue(TEXT("The game has a rebirth item"), Rebirths > 0);
	return true;
}

#endif

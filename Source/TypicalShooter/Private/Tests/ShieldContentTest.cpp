// The shield items of the game (ItemUpgrades R23, R26): rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Items/ItemDefinition.h"
#include "Shield/ItemShieldAbility.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldContentTest, "TypicalShooter.Shield.Content.EveryShieldRecharges", ItemBuildFixture::Flags)
bool FShieldContentTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Shields = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (!Build || !Build->HasRole(ItemBuildTags::Item_Role_Shield))
		{
			continue;
		}
		++Shields;
		TestTrue(Definition->GetName() + TEXT(" works by an ability"), Build->Ability && Build->Ability->IsChildOf<UItemShieldAbility>());
		for (const FGameplayTag& Property : { ItemBuildTags::Item_Property_MaxHeat.GetTag(), ItemBuildTags::Item_Property_Cooling.GetTag() })
		{
			const FItemOwnProperty* Own = Build->FindProperty(Property);
			TestTrue(Definition->GetName() + TEXT(" has ") + Property.ToString(), Own && Own->Value > 0.f);
		}
	}
	TestTrue(TEXT("The game has a shield"), Shields > 0);
	return true;
}

#endif

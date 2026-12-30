// The rebirth items of the game (ItemUpgrades R25, R25a, R26): rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "GameLoop/ItemRebirthAbility.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Items/ItemDefinition.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthContentTest, "TypicalShooter.GameLoop.Rebirth.EveryItemWorks", ItemBuildFixture::Flags)
bool FGameLoopRebirthContentTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Rebirths = 0;
	int32 Souls = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (Build && Build->HasRole(ItemBuildTags::Item_Role_Rebirth))
		{
			++Rebirths;
			const FItemOwnProperty* Own = Build->FindProperty(ItemBuildTags::Item_Property_RebirthHealth);
			TestTrue(Definition->GetName() + TEXT(" has a share of the health"), Own && Own->Value > 0.f);
			TestTrue(Definition->GetName() + TEXT(" has the ability"), Build->Ability && Build->Ability->IsChildOf<UItemRebirthAbility>());
			const auto Has = [Build](const FGameplayTag& Property)
			{
				const FItemOwnProperty* Found = Build->FindProperty(Property);
				return Found && Found->Value > 0.f;
			};
			const bool bHeats = Has(ItemBuildTags::Item_Property_MaxHeat) && Has(ItemBuildTags::Item_Property_Cooling);
			const bool bTakes = Build->Ports.ContainsByPredicate([](const FItemPort& Port) { return Port.Resource.IsValid(); });
			TestTrue(Definition->GetName() + TEXT(" costs either heat that cools or a resource"), bHeats != bTakes);
			Souls += bTakes ? 1 : 0;
		}
	}
	TestTrue(TEXT("The game has a rebirth item for heat"), Rebirths > Souls);
	TestTrue(TEXT("... and one for a resource"), Souls > 0);
	return true;
}

#endif

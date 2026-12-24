// Data validation of loot templates (NoConstantsInCode): the receiver structs are neutral, so a template must bring the numbers.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/DataValidation.h"
#include "Shield/ShieldGameplayAbility.h"
#include "Tests/LootTestFixture.h"
#include "Tests/ReceiverTestParams.h"

namespace LootTemplateValidationTest
{
	int32 CountErrors(const ULootItemTemplate& Template)
	{
		FDataValidationContext Context;
		Template.IsDataValid(Context);
		return Context.GetNumErrors();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootTemplateReceiverNumbersTest, "TypicalShooter.Loot.Validation.ReceiverNumbers", LootTestFixture::Flags)
bool FLootTemplateReceiverNumbersTest::RunTest(const FString& Parameters)
{
	using namespace LootTemplateValidationTest;
	ULootItemTemplate* Template = LootTestFixture::MakeTemplate(EPowerItemType::Receiver, {}, false);
	Template->Receiver.Type = EReceiverSlot::Shield;
	TestEqual(TEXT("A shield without an ability and numbers"), CountErrors(*Template), 2);
	Template->Receiver.Ability = UShieldGameplayAbility::StaticClass();
	Template->Receiver.Shield = ReceiverTestParams::Shield();
	TestEqual(TEXT("A complete shield"), CountErrors(*Template), 0);
	Template->Receiver.Type = EReceiverSlot::Grenade;
	TestEqual(TEXT("A grenade without numbers"), CountErrors(*Template), 1);
	Template->Receiver.Grenade = ReceiverTestParams::Grenade();
	TestEqual(TEXT("A complete grenade"), CountErrors(*Template), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootTemplateContentValidTest, "TypicalShooter.Loot.Validation.Content", LootTestFixture::Flags)
bool FLootTemplateContentValidTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(ULootItemTemplate::StaticClass()->GetClassPathName(), Assets, true);
	TestFalse(TEXT("There are loot templates"), Assets.IsEmpty());
	for (const FAssetData& Asset : Assets)
	{
		const ULootItemTemplate* Template = Cast<ULootItemTemplate>(Asset.GetAsset());
		TestEqual(Asset.PackageName.ToString(), Template ? LootTemplateValidationTest::CountErrors(*Template) : INDEX_NONE, 0);
	}
	return true;
}

#endif

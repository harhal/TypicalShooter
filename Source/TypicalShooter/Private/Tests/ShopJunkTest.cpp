// Tests for junk items (LevelStructures R7): one unit per item, no power grid part, the kind shown in the
// item info panel.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "InventoryItem.h"
#include "ItemFragment.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Items/GameItemSettings.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Items/ItemDefinition.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "Shop/JunkItems.h"
#include "Shop/ShopPrices.h"
#include "Tests/InventoryTestFixture.h"
#include "Tests/ItemBuildTestFixture.h"
#include "UI/InventoryItem/InventoryItem_Presenter.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UObject/StrongObjectPtr.h"

namespace ShopJunkTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopJunkTest, "TypicalShooter.Shop.Junk", ShopJunkTest::Flags)
bool FShopJunkTest::RunTest(const FString& Parameters)
{
	using namespace ShopJunkTest;
	InventoryCoreTest::FFixture F;
	TSet<FString> Names;
	for (int32 Index = 0; Index < JunkItems::KindCount; ++Index)
	{
		const EJunkKind Kind = static_cast<EJunkKind>(Index);
		const FInventoryItemManifest Manifest = GameItems::MakeJunk(Kind);
		const FString Where = JunkItems::GetKindName(Kind).ToString();
		const FJunk_ItemFragment* Junk = Manifest.GetFragmentOfType<FJunk_ItemFragment>();
		TestTrue(Where + TEXT(": a junk fragment of its kind"), Junk && Junk->Kind == Kind);
		TestNull(Where + TEXT(": no power grid part"), Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>());
		const FInfo_ItemFragment* Info = Manifest.GetFragmentOfType<FInfo_ItemFragment>();
		if (TestNotNull(Where + TEXT(": has a name"), Info))
		{
			Names.Add(Info->DisplayName.ToString());
		}
		const UInventoryItem* Item = F.Inventory->AddItem(Manifest, UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index));
		TestEqual(Where + TEXT(": the kind of the item"), JunkItems::GetKind(Item), TOptional<EJunkKind>(Kind));
	}
	TestEqual(TEXT("Every kind has its own name"), Names.Num(), JunkItems::KindCount);
	TestFalse(TEXT("Other items are not junk"),
		JunkItems::GetKind(F.Inventory->AddItem(InventoryCoreTest::NamedManifest(TEXT("Medkit")), UHhGridFunctions::MakeHexAxialCoordFromSpiral(JunkItems::KindCount))).IsSet());
	TestFalse(TEXT("No item, no kind"), JunkItems::GetKind(nullptr).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopJunkKindInfoTest, "TypicalShooter.Inventory.UI.JunkKind", ShopJunkTest::Flags)
bool FShopJunkKindInfoTest::RunTest(const FString& Parameters)
{
	using namespace ShopJunkTest;
	InventoryCoreTest::FFixture F;
	const TSharedRef<SInventoryItemInfo> Info = SNew(SInventoryItemInfo);
	const TStrongObjectPtr<UInventoryItem_Presenter> Presenter(NewObject<UInventoryItem_Presenter>());
	Presenter->SetView(Info);
	for (int32 Index = 0; Index < JunkItems::KindCount; ++Index)
	{
		Presenter->SetModel(F.Inventory->AddItem(GameItems::MakeJunk(static_cast<EJunkKind>(Index)), UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index)));
		const FString Kind = JunkItems::GetKindName(static_cast<EJunkKind>(Index)).ToString();
		TestFalse(TEXT("The kind has a name"), Kind.IsEmpty());
		TestTrue(FString::Printf(TEXT("The info panel names the kind: %s"), *Kind), Info->GetDisplayedDescription().ToString().Contains(Kind));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopJunkPowerTest, "TypicalShooter.Shop.JunkBatteryAndSoul", ShopJunkTest::Flags)
bool FShopJunkPowerTest::RunTest(const FString& Parameters)
{
	const FInventoryItemManifest Battery = GameItems::MakeBattery();
	const FInventoryItemManifest Soul = GameItems::MakeSoul();
	const FJunk_ItemFragment* BatteryJunk = Battery.GetFragmentOfType<FJunk_ItemFragment>();
	const FJunk_ItemFragment* SoulJunk = Soul.GetFragmentOfType<FJunk_ItemFragment>();
	TestTrue(TEXT("The battery of mechanisms is junk"), BatteryJunk && BatteryJunk->Kind == EJunkKind::Battery);
	TestTrue(TEXT("The soul of mechanisms is junk"), SoulJunk && SoulJunk->Kind == EJunkKind::Soul);
	TestNotNull(TEXT("A battery found as junk starts a mechanism"), GameItems::MakeJunk(EJunkKind::Battery).GetFragmentOfType<FPowerResource_ItemFragment>());
	for (const FJunkKindOdds& Odds : GameItems::GetJunkOdds())
	{
		const bool bPowers = Odds.Kind == EJunkKind::Battery || Odds.Kind == EJunkKind::Soul;
		TestTrue(TEXT("Every kind is found"), Odds.Weight > 0.f);
		TestEqual(JunkItems::GetKindName(Odds.Kind).ToString() + TEXT(": rare if it powers mechanisms"), Odds.bRare, bPowers);
	}

	const FGameplayTag Power = ItemBuildFixture::Role(TEXT("Power"));
	const auto GivenPower = [&Power](const FInventoryItemManifest& Item)
	{
		float Given = 0.f;
		if (const FItemBuild_ItemFragment* Build = Item.GetFragmentOfType<FItemBuild_ItemFragment>(); Build && Build->Roles.HasTagExact(Power))
		{
			for (const FItemUpgradeContribution& Contribution : Build->Contributions)
			{
				for (const FItemPropertyChange& Change : Contribution.Changes)
				{
					Given += Change.Property == ItemBuildFixture::Property(TEXT("Power")) ? Change.Value : 0.f;
				}
			}
		}
		return Given;
	};
	const UItemDefinition* Cell = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Items/Definitions/Common/Common/Common/DA_Item_PowerCell.DA_Item_PowerCell"));
	if (TestNotNull(TEXT("The power cell"), Cell))
	{
		TestTrue(TEXT("A battery powers what it is connected to, less than a power cell"), GivenPower(Battery) > 0.f && GivenPower(Battery) < GivenPower(Cell->Manifest));
	}
	return true;
}

#endif

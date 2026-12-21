// Tests for junk items (LevelStructures R7): three kinds, one unit per item, no power grid part, the kind shown in the
// item info panel.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItem.h"
#include "ItemFragment.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "Tests/InventoryTestFixture.h"
#include "UI/InventoryItem/InventoryItem_Presenter.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UObject/StrongObjectPtr.h"

namespace ShopJunkTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const EJunkKind Kinds[] = {EJunkKind::Scrap, EJunkKind::Sulfur, EJunkKind::Gossip};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopJunkTest, "TypicalShooter.Shop.Junk", ShopJunkTest::Flags)
bool FShopJunkTest::RunTest(const FString& Parameters)
{
	using namespace ShopJunkTest;
	InventoryCoreTest::FFixture F;
	TSet<FString> Names;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Kinds); ++Index)
	{
		const EJunkKind Kind = Kinds[Index];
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
		const UInventoryItem* Item = F.Inventory->AddItem(Manifest, FHhAxialCoord(Index, 0));
		TestEqual(Where + TEXT(": the kind of the item"), JunkItems::GetKind(Item), TOptional<EJunkKind>(Kind));
	}
	TestEqual(TEXT("Three kinds, three names"), Names.Num(), 3);
	TestFalse(TEXT("Other items are not junk"),
		JunkItems::GetKind(F.Inventory->AddItem(InventoryCoreTest::NamedManifest(TEXT("Medkit")), FHhAxialCoord(0, 1))).IsSet());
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
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Kinds); ++Index)
	{
		Presenter->SetModel(F.Inventory->AddItem(GameItems::MakeJunk(Kinds[Index]), FHhAxialCoord(Index, 0)));
		const FString Kind = JunkItems::GetKindName(Kinds[Index]).ToString();
		TestFalse(TEXT("The kind has a name"), Kind.IsEmpty());
		TestTrue(FString::Printf(TEXT("The info panel names the kind: %s"), *Kind), Info->GetDisplayedDescription().ToString().Contains(Kind));
	}
	return true;
}

#endif

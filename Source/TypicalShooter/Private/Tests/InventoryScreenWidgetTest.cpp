// Parts of the C++ inventory screen (InventoryUI R-S1, R-S10, R-S11) without a window.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryTestFixture.h"
#include "SlateTreeTestUtils.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/DestroyZone.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Input/SButton.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryScreenPartsTest, "TypicalShooter.Inventory.UI.ScreenParts", InventoryCoreTest::Flags)
bool FInventoryScreenPartsTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UInventoryScreenWidget> Screen(NewObject<UInventoryScreenWidget>());
	TestEqual(TEXT("Hidden until the inventory opens"), Screen->GetVisibility(), ESlateVisibility::Collapsed);
	Screen->TakeWidget();
	TestNotNull(TEXT("Player grid"), Screen->GetPlayerGrid());
	TestTrue(TEXT("Stats panel"), Screen->GetStatsPanel().IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryButtonsFocusTest, "TypicalShooter.Inventory.UI.KeysAfterButtonClick", InventoryCoreTest::Flags)
bool FInventoryButtonsFocusTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UInventoryScreenWidget> Screen(NewObject<UInventoryScreenWidget>());
	const TSharedRef<SWidget> Slate = Screen->TakeWidget();
	// A focused button makes Slate spend Tab / arrows / Enter on navigation: they never reach the game.
	const TSharedPtr<SButton> TakeAll = SlateTreeTestUtils::FindFirst<SButton>(Slate, TEXT("SButton"));
	if (TestTrue(TEXT("Take all button"), TakeAll.IsValid()))
	{
		TestFalse(TEXT("It does not take the focus"), TakeAll->SupportsKeyboardFocus());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryDestroyZoneTest, "TypicalShooter.Inventory.UI.DestroyZone", InventoryCoreTest::Flags)
bool FInventoryDestroyZoneTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	UInventoryComponent* Other = F.MakeInventory();
	UInventoryItem* Own = F.Inventory->AddItem(NamedManifest(TEXT("Own")), CellA);
	Other->AddItem(NamedManifest(TEXT("Foreign")), CellA);
	const TStrongObjectPtr<UItemsContainer_Presenter> OwnPresenter(UItemsContainer_Presenter::CreatePresenter(F.Inventory));
	const TStrongObjectPtr<UItemsContainer_Presenter> OtherPresenter(UItemsContainer_Presenter::CreatePresenter(Other));
	const TSharedRef<SInventoryGrid> OwnGrid = SNew(SInventoryGrid);
	const TSharedRef<SInventoryGrid> OtherGrid = SNew(SInventoryGrid);
	OwnPresenter->SetView(OwnGrid);
	OtherPresenter->SetView(OtherGrid);

	UInventoryItem* Dropped = nullptr;
	const TSharedRef<SDestroyZone> Zone = SNew(SDestroyZone)
		.CanDestroy_Lambda([Own](const UInventoryItem* Item) { return Item == Own; })
		.OnItemDropped_Lambda([&Dropped](UInventoryItem* Item) { Dropped = Item; });

	const TOptional<FInventoryItemDragPayload> Foreign = OtherGrid->MakeDragPayload(CellA);
	const TOptional<FInventoryItemDragPayload> Payload = OwnGrid->MakeDragPayload(CellA);
	if (!TestTrue(TEXT("Both items can be dragged"), Foreign.IsSet() && Payload.IsSet()))
	{
		return false;
	}
	TestFalse(TEXT("A container's item is refused"), Zone->DropPayload(*Foreign));
	TestNull(TEXT("and not reported"), Dropped);
	TestTrue(TEXT("An own item is accepted"), Zone->DropPayload(*Payload));
	TestTrue(TEXT("and reported"), Dropped == Own);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

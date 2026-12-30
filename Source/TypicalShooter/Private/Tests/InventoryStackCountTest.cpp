// The count of a stack on its cell and in the item panel (LootGeneration R20).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "InventoryStacks.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "Tests/InventoryTestFixture.h"
#include "UI/InventoryItem/InventoryItem_Presenter.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Slate/InventoryGridItem.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStackCountTest, "TypicalShooter.Inventory.UI.StackCount", InventoryCoreTest::Flags)
bool FInventoryStackCountTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	const TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid).HexSize(50.f);
	const TStrongObjectPtr<UItemsContainer_Presenter> Presenter(UItemsContainer_Presenter::CreatePresenter(TScriptInterface<IItemsContainer_Model>(F.Inventory)));
	Presenter->SetView(Grid);
	const FInventoryItemManifest Bone = GameItems::MakeJunk(ItemTags::Item_Kind_Bone);
	UInventoryItem* Stack = InventoryStacks::Add(*F.Inventory, Bone);
	const auto Shown = [&Grid]() { return Grid->GetItemViewAt(CellA)->GetCountText().ToString(); };
	TestEqual(TEXT("A single item has no number"), Shown(), FString());

	const TSharedRef<SInventoryItemInfo> Info = SNew(SInventoryItemInfo);
	const TStrongObjectPtr<UInventoryItem_Presenter> InfoPresenter(NewObject<UInventoryItem_Presenter>());
	InfoPresenter->SetModel(Stack);
	InfoPresenter->SetView(Info);
	const FString Name = Stack->GetItemName().ToString();
	TestEqual(TEXT("nor in the panel"), Info->GetDisplayedName().ToString(), Name);

	InventoryStacks::Add(*F.Inventory, Bone);
	InventoryStacks::Add(*F.Inventory, Bone);
	TestEqual(TEXT("The number follows the stack"), Shown(), FString(TEXT("3")));
	const FString InPanel = Info->GetDisplayedName().ToString();
	TestTrue(TEXT("The panel names the item and the number"), InPanel.Contains(Name) && InPanel.Contains(TEXT("3")));

	InfoPresenter->SetModel(nullptr);
	InventoryStacks::RemoveUnit(*F.Inventory, *Stack);
	TestEqual(TEXT("down too"), Shown(), FString(TEXT("2")));
	TestFalse(TEXT("A panel without an item does not follow the old one"), Info->HasItem());
	InventoryStacks::RemoveUnit(*F.Inventory, *Stack);
	TestEqual(TEXT("until one is left"), Shown(), FString());
	return true;
}

#endif

// Inventory screen controls (Docs/Features/InventoryUI.md, R-S6 - R-S11): one item all commands act on, a click working
// like gamepad A, the quick transfer between two grids, destroying an item, buttons leaving the focus to the game.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Engine/LocalPlayer.h"
#include "Tests/InventoryTestFixture.h"
#include "UI/InventoryUISubsystem.h"
#if WITH_EDITOR
#include "WidgetBlueprint.h"
#endif

namespace InventoryScreenControlsTest
{
	UInventoryUISubsystem* MakeUI()
	{
		// Local player subsystems must live inside a local player; the logic needs nothing else.
		return NewObject<UInventoryUISubsystem>(NewObject<ULocalPlayer>(GEngine));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryActionItemTest, "TypicalShooter.Inventory.UI.ActionItem", InventoryCoreTest::Flags)
bool FInventoryActionItemTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	UInventoryItem* Medkit = F.Add(CellA);
	UInventoryItem* Ammo = F.Add(CellB);
	UInventoryUISubsystem* UI = InventoryScreenControlsTest::MakeUI();
	UI->SetNavigableContainers({ F.Inventory });

	UI->SetHoveredItem(Ammo);
	TestTrue(TEXT("Mouse: the hovered item"), UI->GetDisplayedItem() == Ammo);
	UI->SetCursorActive(true);
	TestTrue(TEXT("The cursor takes over: the item under it"), UI->GetDisplayedItem() == Medkit);
	UI->MoveCursor(FVector2D(-1.f, 0.f));
	TestNull(TEXT("The cursor on an empty cell: nothing, not the item under the mouse"), UI->GetDisplayedItem());

	UI->SelectItem(Medkit);
	TestTrue(TEXT("The selected item wins over the cursor"), UI->GetDisplayedItem() == Medkit);
	UI->SetCursorActive(false);
	TestTrue(TEXT("The selected item wins over the mouse"), UI->GetDisplayedItem() == Medkit);
	UI->CancelSelection();
	TestTrue(TEXT("Without a selection the pointed item is back"), UI->GetDisplayedItem() == Ammo);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryClickPlacesItemTest, "TypicalShooter.Inventory.UI.ClickPlacesItem", InventoryCoreTest::Flags)
bool FInventoryClickPlacesItemTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	UInventoryComponent* Container = F.MakeInventory(1);
	UInventoryItem* Medkit = F.Inventory->AddItem(NamedManifest(TEXT("Medkit")), CellA);
	UInventoryItem* Ammo = F.Inventory->AddItem(NamedManifest(TEXT("Ammo")), CellB);
	UInventoryUISubsystem* UI = InventoryScreenControlsTest::MakeUI();
	UI->SetNavigableContainers({ Container, F.Inventory });

	UI->ConfirmAtCell(F.Inventory, CellD);
	TestNull(TEXT("A click on an empty cell picks up nothing"), UI->GetSelectedItem());
	UI->ConfirmAtCell(F.Inventory, CellA);
	TestTrue(TEXT("A click picks the item up"), UI->GetSelectedItem() == Medkit);
	UI->ConfirmAtCell(F.Inventory, CellA);
	TestNull(TEXT("A click on it puts it back"), UI->GetSelectedItem());

	UI->ConfirmAtCell(F.Inventory, CellA);
	UI->ConfirmAtCell(F.Inventory, CellC);
	TestTrue(TEXT("A click on an empty cell moves it there"), F.LocationOf(Medkit) == TOptional<FHhAxialCoord>(CellC));
	TestNull(TEXT("Nothing selected after the move"), UI->GetSelectedItem());

	UI->ConfirmAtCell(F.Inventory, CellC);
	UI->ConfirmAtCell(F.Inventory, CellB);
	TestTrue(TEXT("A click on another item swaps them"), F.LocationOf(Medkit) == TOptional<FHhAxialCoord>(CellB)
		&& F.LocationOf(Ammo) == TOptional<FHhAxialCoord>(CellC));

	UI->ConfirmAtCell(F.Inventory, CellB);
	UI->ConfirmAtCell(Container, FHhAxialCoord(2, 0));
	TestTrue(TEXT("A cell outside the grid does nothing"), UI->GetSelectedItem() == Medkit);
	UI->ConfirmAtCell(Container, CellA);
	TestEqual(TEXT("A click in the other grid moves it there"), NameOf(FFixture::ItemAt(Container, CellA)), FString(TEXT("Medkit")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryQuickTransferTest, "TypicalShooter.Inventory.UI.QuickTransfer", InventoryCoreTest::Flags)
bool FInventoryQuickTransferTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	UInventoryComponent* Container = F.MakeInventory(0); // a single cell
	F.Inventory->AddItem(NamedManifest(TEXT("Medkit")), CellB);
	UInventoryItem* Ammo = F.Inventory->AddItem(NamedManifest(TEXT("Ammo")), CellC);
	UInventoryUISubsystem* UI = InventoryScreenControlsTest::MakeUI();

	UI->SetNavigableContainers({ F.Inventory });
	TestFalse(TEXT("No other grid: nothing happens"), UI->QuickTransfer(FFixture::ItemAt(F.Inventory, CellB)));
	TestFalse(TEXT("No item: nothing happens"), UI->QuickTransfer(nullptr));

	UI->SetNavigableContainers({ Container, F.Inventory });
	UI->SelectItem(FFixture::ItemAt(F.Inventory, CellB));
	TestTrue(TEXT("Into the container"), UI->QuickTransfer(UI->GetDisplayedItem()));
	TestEqual(TEXT("Its first free cell"), NameOf(FFixture::ItemAt(Container, CellA)), FString(TEXT("Medkit")));
	TestNull(TEXT("The transferred item is no longer selected"), UI->GetSelectedItem());

	TestFalse(TEXT("A full container refuses"), UI->QuickTransfer(Ammo));
	TestTrue(TEXT("The refused item stays"), F.LocationOf(Ammo) == TOptional<FHhAxialCoord>(CellC));

	TestTrue(TEXT("Back to the player"), UI->QuickTransfer(FFixture::ItemAt(Container, CellA)));
	TestEqual(TEXT("The player has both"), F.Inventory->GetNumItems(), 2);
	TestEqual(TEXT("The container is empty"), Container->GetNumItems(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryDestroyItemTest, "TypicalShooter.Inventory.Core.DestroyItem", InventoryCoreTest::Flags)
bool FInventoryDestroyItemTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	UInventoryComponent* Other = F.MakeInventory();
	UInventoryItem* Medkit = F.Add(CellA);
	UInventoryItem* Foreign = Other->AddItem(FInventoryItemManifest(), CellA);
	int32 NumLayoutEvents = 0;
	F.Inventory->GetLayoutChangedDelegate().AddLambda([&NumLayoutEvents](UInventoryComponent*, const FInventoryLayoutChange&) { ++NumLayoutEvents; });

	TestFalse(TEXT("No item"), F.Inventory->DestroyItem(nullptr));
	TestFalse(TEXT("An item of another inventory"), F.Inventory->DestroyItem(Foreign));
	TestEqual(TEXT("It stays there"), Other->GetNumItems(), 1);

	F.Inventory->SetLocked(true);
	TestFalse(TEXT("A locked inventory refuses"), F.Inventory->DestroyItem(Medkit));
	F.Inventory->SetLocked(false);
	F.Actor->SetRole(ROLE_SimulatedProxy);
	TestFalse(TEXT("A client refuses"), F.Inventory->DestroyItem(Medkit));
	F.Actor->SetRole(ROLE_Authority);
	TestEqual(TEXT("Refusals report no layout change"), NumLayoutEvents, 0);

	TestTrue(TEXT("Destroyed"), F.Inventory->DestroyItem(Medkit));
	TestEqual(TEXT("Nothing left"), F.Inventory->GetNumItems(), 0);
	TestEqual(TEXT("One layout event"), NumLayoutEvents, 1);
	TestFalse(TEXT("Not twice"), F.Inventory->DestroyItem(Medkit));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryHoldToDestroyTest, "TypicalShooter.Inventory.UI.HoldToDestroy", InventoryCoreTest::Flags)
bool FInventoryHoldToDestroyTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	FFixture F;
	UInventoryComponent* Container = F.MakeInventory();
	UInventoryItem* Medkit = F.Add(CellA);
	UInventoryItem* Ammo = F.Add(CellB);
	UInventoryItem* Foreign = Container->AddItem(FInventoryItemManifest(), CellA);
	UInventoryUISubsystem* UI = InventoryScreenControlsTest::MakeUI();
	UI->SetNavigableContainers({ Container, F.Inventory });
	int32 NumEvents = 0;
	UI->OnDestroyHoldChanged.AddLambda([&NumEvents]() { ++NumEvents; });
	const float Half = FHoldToDestroy::Duration * 0.5f;
	auto Tick = [&](const bool bHeld, const float Time) { return UI->TickDestroyHold(bHeld, F.Inventory, Time); };

	UI->SetHoveredItem(Medkit);
	TestNull(TEXT("Not held: nothing"), Tick(false, 10.f));
	TestNull(TEXT("Half of the hold: not yet"), Tick(true, Half));
	TestEqual(TEXT("The indicator shows half"), UI->GetDestroyHold().GetProgress(), 0.5f, 0.01f);
	TestTrue(TEXT("The indicator is on the item"), UI->GetDestroyHold().GetItem() == Medkit);
	TestEqual(TEXT("The views are told"), NumEvents, 1);

	TestNull(TEXT("Released early"), Tick(false, 0.f));
	TestEqual(TEXT("The hold is dropped"), UI->GetDestroyHold().GetProgress(), 0.f);
	TestNull(TEXT("It starts over"), Tick(true, Half * 1.5f));
	TestTrue(TEXT("The whole hold destroys the item"), Tick(true, Half) == Medkit);
	TestNull(TEXT("Still held: the next item is safe"), Tick(true, 10.f));

	Tick(false, 0.f);
	Tick(true, Half);
	UI->SetHoveredItem(Ammo);
	TestNull(TEXT("Another item: the hold is cancelled"), Tick(true, 10.f));
	TestNull(TEXT("Until the key is released"), Tick(true, 10.f));
	Tick(false, 0.f);
	TestTrue(TEXT("A new hold takes the new item"), Tick(true, 10.f) == Ammo);

	Tick(false, 0.f);
	UI->SetHoveredItem(Foreign);
	TestNull(TEXT("Items of a container are not destroyed"), Tick(true, 10.f));
	return true;
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryButtonsFocusTest, "TypicalShooter.Inventory.UI.KeysAfterButtonClick", InventoryCoreTest::Flags)
bool FInventoryButtonsFocusTest::RunTest(const FString& Parameters)
{
	// A focused button makes Slate spend Tab / arrows / Enter on navigation: they never reach the game.
	for (const TCHAR* Path : {TEXT("/Game/Inventory/UI/BP_InventoryGrid.BP_InventoryGrid"), TEXT("/Game/Inventory/UI/BP_ContainerGrid.BP_ContainerGrid")})
	{
		const UWidgetBlueprint* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, Path);
		if (!TestNotNull(Path, Blueprint))
		{
			continue;
		}
		int32 NumButtons = 0;
		Blueprint->WidgetTree->ForEachWidget([this, &NumButtons](UWidget* Widget)
		{
			if (const UButton* Button = Cast<UButton>(Widget))
			{
				++NumButtons;
				TestFalse(FString::Printf(TEXT("%s does not take the focus"), *Button->GetName()), Button->GetIsFocusable());
			}
		});
		TestTrue(FString::Printf(TEXT("%s has buttons"), Path), NumButtons > 0);
	}
	return true;
}
#endif

#endif // WITH_DEV_AUTOMATION_TESTS

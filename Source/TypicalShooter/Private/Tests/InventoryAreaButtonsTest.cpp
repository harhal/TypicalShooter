// The debug buttons over the closed areas of the inventory (ItemUpgrades R28a), without PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/InventorySlotLayout.h"
#include "Tests/InventoryTestFixture.h"
#include "UI/Slate/InventoryAreaButtons.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryDebugUnlockAreaTest, "TypicalShooter.Inventory.UI.DebugUnlockArea", InventoryCoreTest::Flags)
bool FInventoryDebugUnlockAreaTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCoreTest;
	UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
	Layout->Radius = 4;
	Layout->Slots = { { FHhAxialCoord(0, 0) }, { FHhAxialCoord(3, 0) }, { FHhAxialCoord(-3, 0) } };
	FFixture F;
	F.Inventory->SetSlots(Layout, { 0 });

	const TSharedRef<SInventoryAreaButtons> Buttons = SNew(SInventoryAreaButtons)
		.OnPressed_Lambda([&F](const int32 Area) { F.Inventory->OpenArea(Area); });
	TestTrue(TEXT("No inventory, no buttons"), Buttons->GetAreas().IsEmpty());
	Buttons->SetInventory(F.Inventory);
	TestTrue(TEXT("Every closed area has a button"), Buttons->GetAreas() == TArray<int32>({ 1, 2 }));

	Buttons->Press(0);
	TestEqual(TEXT("An open area has none to press"), Buttons->GetAreas().Num(), 2);
	Buttons->Press(2);
	TestTrue(TEXT("A press opens the area"), F.Inventory->IsAreaOpen(2));
	TestTrue(TEXT("... and its button is gone"), Buttons->GetAreas() == TArray<int32>({ 1 }));
	F.Inventory->SetSlots(Layout, { 0 });
	TestEqual(TEXT("A closed again area gets it back"), Buttons->GetAreas().Num(), 2);

	Buttons->SetInventory(F.MakeInventory(2));
	TestTrue(TEXT("A grid without areas has no buttons"), Buttons->GetAreas().IsEmpty());
	F.Inventory->OpenArea(1);
	TestTrue(TEXT("The left inventory is not followed"), Buttons->GetAreas().IsEmpty());
	return true;
}

#endif

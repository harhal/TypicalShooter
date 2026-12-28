// The character's inventory: slots and areas that open one by one (ItemUpgrades R2, R27).

#include "Tests/InventoryTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildSettings.h"

namespace InventorySlotsTest
{
	using InventoryCoreTest::FFixture;

	const UInventorySlotLayout* GetLayout() { return GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous(); }

	int32 AreaAt(const int32 Q, const int32 R) { return GetLayout()->GetArea(FHhAxialCoord(Q, R)); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventorySlotsClosedAreaTest, "TypicalShooter.Inventory.Slots.ClosedAreaTakesNothing", InventoryCoreTest::Flags)
bool FInventorySlotsClosedAreaTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotsTest;
	FFixture F;
	F.Inventory->SetSlots(GetLayout(), { AreaAt(0, 0) });
	const FHhAxialCoord Shield(0, -3);

	UInventoryItem* Item = F.Add(FHhAxialCoord(1, 0));
	TestNotNull(TEXT("The open area takes items"), Item);
	TestNull(TEXT("A closed one does not"), F.Add(Shield));
	TestFalse(TEXT("... nor by a transfer"), F.Inventory->TransferItem(Item, F.Inventory, Shield));
	TestTrue(TEXT("... and the item stays"), F.LocationOf(Item) == TOptional<FHhAxialCoord>(FHhAxialCoord(1, 0)));
	TestEqual(TEXT("The whole inventory is shown"), F.Inventory->GetMaxGridRadius(), GetLayout()->Radius);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventorySlotsOpenAreaTest, "TypicalShooter.Inventory.Slots.OpenArea", InventoryCoreTest::Flags)
bool FInventorySlotsOpenAreaTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotsTest;
	FFixture F;
	TestFalse(TEXT("An inventory without slots has no areas"), F.Inventory->OpenArea(0));
	F.Inventory->SetSlots(GetLayout(), { AreaAt(0, 0) });
	int32 NumChanges = 0;
	F.Inventory->GetGridRadiusChangedDelegate()->AddLambda([&NumChanges] { ++NumChanges; });

	const FHhAxialCoord Shield(0, -3);
	const int32 ShieldArea = AreaAt(0, -3);
	TestFalse(TEXT("Closed at first"), F.Inventory->IsAreaOpen(ShieldArea));
	TestTrue(TEXT("Opens"), F.Inventory->OpenArea(ShieldArea));
	TestTrue(TEXT("Open"), F.Inventory->IsAreaOpen(ShieldArea));
	TestEqual(TEXT("The change is told once"), NumChanges, 1);
	TestNotNull(TEXT("Its slot takes an item"), F.Add(Shield));
	TestNull(TEXT("The other areas are still closed"), F.Add(FHhAxialCoord(0, 3)));

	TestFalse(TEXT("An open area does not open again"), F.Inventory->OpenArea(ShieldArea));
	TestFalse(TEXT("There is no such area"), F.Inventory->OpenArea(GetLayout()->Slots.Num()));
	TestFalse(TEXT("... nor a negative one"), F.Inventory->OpenArea(INDEX_NONE));
	TestEqual(TEXT("Refusals change nothing"), NumChanges, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventorySlotsLastTest, "TypicalShooter.Inventory.Slots.FreeLocationTakesSlotsLast", InventoryCoreTest::Flags)
bool FInventorySlotsLastTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotsTest;
	FFixture F;
	F.Inventory->SetSlots(GetLayout(), { AreaAt(0, 0), AreaAt(3, 0) });
	const int32 NumOpenCells = UHhGridFunctions::GetHexSpiralLength(GetLayout()->Radius) * 2 / GetLayout()->Slots.Num();

	TArray<FHhAxialCoord> Taken;
	while (const TOptional<FHhAxialCoord> Free = F.Inventory->FindFreeLocation())
	{
		if (!TestNotNull(TEXT("A free cell takes an item"), F.Add(Free.GetValue())))
		{
			return false;
		}
		Taken.Add(Free.GetValue());
	}
	if (!TestEqual(TEXT("Every cell of the open areas was filled"), Taken.Num(), NumOpenCells))
	{
		return false;
	}
	TestTrue(TEXT("The slots were left for last, the central one first"),
		Taken.Last(1) == FHhAxialCoord(0, 0) && Taken.Last() == FHhAxialCoord(3, 0));
	return true;
}

#endif

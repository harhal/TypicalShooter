// Which receiver works in each receiver slot: a receiver of the slot's type in the slot cell fed with at least its
// required power (power grid R4, R4a, R6, R6a; receiver abilities R1, R2). Bare game world, server side.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Tests/InventoryTestFixture.h"

namespace PowerGridReceiversTest
{
	FInventoryItemManifest Manifest(const EPowerItemType Type, const int32 Power = 1, const int32 RequiredPower = 1,
		const EReceiverSlot ReceiverType = EReceiverSlot::Weapon)
	{
		FPowerGrid_ItemFragment Fragment;
		Fragment.ItemType = Type;
		Fragment.Source.Power = Power;
		Fragment.Receiver.RequiredPower = RequiredPower;
		Fragment.Receiver.Type = ReceiverType;
		FInventoryItemManifest Result;
		Result.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerGrid_ItemFragment>(Fragment));
		return Result;
	}

	UPowerGridComponent* AddGrid(AActor* Actor)
	{
		UPowerGridComponent* Grid = NewObject<UPowerGridComponent>(Actor, TEXT("PowerGrid"));
		Grid->RegisterComponent();
		return Grid;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerGridActiveReceiverTest, "TypicalShooter.PowerGrid.Receivers.ActiveInSlot", InventoryCoreTest::Flags)
bool FPowerGridActiveReceiverTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridReceiversTest;
	InventoryCoreTest::FFixture F;
	UPowerGridComponent* Grid = AddGrid(F.Actor);
	const FHhAxialCoord PrimaryCell = ReceiverSlots::GetLocation(EReceiverSlot::Weapon);
	const FHhAxialCoord AlternateCell = ReceiverSlots::GetLocation(EReceiverSlot::Grenade);
	const FHhAxialCoord AirCell = ReceiverSlots::GetLocation(EReceiverSlot::Shield);

	F.Inventory->AddItem(Manifest(EPowerItemType::Source, 1), FHhAxialCoord(0, 0));
	UInventoryItem* Rifle = F.Inventory->AddItem(Manifest(EPowerItemType::Receiver), PrimaryCell);
	UInventoryItem* Hungry = F.Inventory->AddItem(Manifest(EPowerItemType::Receiver, 1, 2, EReceiverSlot::Grenade), AlternateCell);
	F.Inventory->AddItem(Manifest(EPowerItemType::Connector), AirCell);
	UInventoryItem* Stored = F.Inventory->AddItem(Manifest(EPowerItemType::Receiver), FHhAxialCoord(1, -1));

	TestTrue(TEXT("Powered receiver in the primary slot works (R5, R6)"), Grid->GetActiveReceiver(EReceiverSlot::Weapon) == Rifle);
	TestTrue(TEXT("Underpowered receiver lies in the alternate slot"), Grid->GetSlotReceiver(EReceiverSlot::Grenade) == Hungry);
	TestNull(TEXT("... but does not work: power below its requirement (R6)"), Grid->GetActiveReceiver(EReceiverSlot::Grenade));
	TestNull(TEXT("A connector in the air slot is no receiver (R4a)"), Grid->GetSlotReceiver(EReceiverSlot::Shield));
	TestNull(TEXT("No action without a receiver (R6a)"), Grid->GetActiveReceiver(EReceiverSlot::Shield));
	TestTrue(TEXT("A powered receiver outside the slots is only stored"), Grid->IsItemPowered(Stored));
	TestFalse(TEXT("... and has no slot"), Grid->GetItemSlot(Stored).IsSet());
	TestTrue(TEXT("Slot of a receiver in a slot cell"), Grid->GetItemSlot(Rifle) == TOptional<EReceiverSlot>(EReceiverSlot::Weapon));

	TestTrue(TEXT("Move the rifle out of its slot"), F.Inventory->MoveItem(Rifle, FHhAxialCoord(0, 1)));
	TestNull(TEXT("Primary slot is empty now"), Grid->GetActiveReceiver(EReceiverSlot::Weapon));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerGridReceiverOwnSlotTest, "TypicalShooter.PowerGrid.Receivers.OnlyInOwnSlot", InventoryCoreTest::Flags)
bool FPowerGridReceiverOwnSlotTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridReceiversTest;
	InventoryCoreTest::FFixture F;
	UPowerGridComponent* Grid = AddGrid(F.Actor);
	F.Inventory->AddItem(Manifest(EPowerItemType::Source, 1), FHhAxialCoord(0, 0));

	for (const EReceiverSlot Type : ReceiverSlots::GetAll())
	{
		UInventoryItem* Receiver = F.Inventory->AddItem(Manifest(EPowerItemType::Receiver, 1, 1, Type), ReceiverSlots::GetLocation(Type));
		TestTrue(TEXT("A receiver works in the slot of its type (R1)"), Grid->GetActiveReceiver(Type) == Receiver);
	}

	// Swap the weapon and the grenade: both lie in a foreign slot now.
	UInventoryItem* Weapon = Grid->GetSlotReceiver(EReceiverSlot::Weapon);
	UInventoryItem* Grenade = Grid->GetSlotReceiver(EReceiverSlot::Grenade);
	TestTrue(TEXT("Swap weapon and grenade"), F.Inventory->TransferItem(Weapon, F.Inventory, ReceiverSlots::GetLocation(EReceiverSlot::Grenade)));
	TestTrue(TEXT("The weapon lies in the grenade slot"), Grid->GetSlotReceiver(EReceiverSlot::Grenade) == Weapon);
	TestTrue(TEXT("... and is powered"), Grid->IsItemPowered(Weapon));
	TestNull(TEXT("... but does not work there (R2)"), Grid->GetActiveReceiver(EReceiverSlot::Grenade));
	TestTrue(TEXT("The grenade lies in the weapon slot"), Grid->GetSlotReceiver(EReceiverSlot::Weapon) == Grenade);
	TestNull(TEXT("... but does not work there (R2)"), Grid->GetActiveReceiver(EReceiverSlot::Weapon));
	TestTrue(TEXT("The shield keeps working"), Grid->GetActiveReceiver(EReceiverSlot::Shield) != nullptr);
	return true;
}

#endif

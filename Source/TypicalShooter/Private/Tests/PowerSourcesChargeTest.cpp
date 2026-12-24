// Source charges (power sources R1, R2, R5): a source with a capacity works while it has charges, starts full, keeps its
// charges when moved between inventories; charging a receiver costs each working charged source feeding it 1 charge.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/InventoryTestFixture.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "Tests/PowerGridTestFixture.h"

namespace PowerSourcesChargeTest
{
	FInventoryItemManifest ChargedSource(const int32 Capacity, const int32 Power = 1)
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Source);
		FPowerSourceParams& Source = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source;
		Source.Capacity = Capacity;
		Source.Power = Power;
		Source.Refill = EPowerSourceRefill::Pain;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesChargeDrivesGridTest, "TypicalShooter.PowerSources.Charge.DrivesGrid", ShootingTest::Flags)
bool FPowerSourcesChargeDrivesGridTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesChargeTest;
	InventoryCoreTest::FFixture F;
	UPowerGridComponent* Grid = NewObject<UPowerGridComponent>(F.Actor);
	Grid->RegisterComponent();

	FPowerSourceParams Defaults;
	TestFalse(TEXT("A source has no charges by default"), Defaults.UsesCharge());
	TestEqual(TEXT("... and no refill"), Defaults.Refill, EPowerSourceRefill::None);

	UInventoryItem* Source = F.Inventory->AddItem(ChargedSource(4), FHhAxialCoord(0, 0));
	TestEqual(TEXT("A new source starts full"), Source->GetCharge(), 4);
	TestTrue(TEXT("With charges it works (R2)"), Grid->IsItemPowered(Source));
	Source->SetCharge(0);
	TestFalse(TEXT("A charge change re-solves the grid: empty = off (R2)"), Grid->IsItemPowered(Source));
	Source->SetCharge(1);
	TestTrue(TEXT("One charge is enough"), Grid->IsItemPowered(Source));
	Source->SetCharge(-3);
	TestEqual(TEXT("Charges are never negative"), Source->GetCharge(), 0);

	UInventoryItem* Plain = F.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(1, 0));
	TestEqual(TEXT("A source without capacity has no charges"), Plain->GetCharge(), 0);
	TestTrue(TEXT("... and always works"), Grid->IsItemPowered(Plain));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesChargeCarriedTest, "TypicalShooter.PowerSources.Charge.CarriedOnTransfer", ShootingTest::Flags)
bool FPowerSourcesChargeCarriedTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesChargeTest;
	InventoryCoreTest::FFixture F;
	UInventoryComponent* Container = NewObject<UInventoryComponent>(F.World->SpawnActor<AActor>());
	Container->SetGridRadius(2);
	Container->RegisterComponent();

	UInventoryItem* Source = F.Inventory->AddItem(ChargedSource(5), FHhAxialCoord(0, 0));
	Source->SetCharge(2);
	F.Inventory->TransferItem(Source, Container, FHhAxialCoord(0, 0));
	UInventoryItem* Stored = Container->GetItemAt(FHhAxialCoord(0, 0));
	TestEqual(TEXT("Moved out, the source keeps its charges (R5)"), Stored ? Stored->GetCharge() : -1, 2);

	Container->TransferItem(Stored, F.Inventory, FHhAxialCoord(1, 0));
	UInventoryItem* Back = F.Inventory->GetItemAt(FHhAxialCoord(1, 0));
	TestEqual(TEXT("... and back in"), Back ? Back->GetCharge() : -1, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesChargeSpendTest, "TypicalShooter.PowerSources.Charge.PayForCharging", ShootingTest::Flags)
bool FPowerSourcesChargeSpendTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesChargeTest;
	const ShootingTest::FWorldFixture F(true);
	const PowerGridTest::FArmed A(F);
	const UPowerGridComponent* Grid = A.Character->FindComponentByClass<UPowerGridComponent>();

	UInventoryItem* Big = A.Inventory->AddItem(ChargedSource(3), FHhAxialCoord(0, 0));
	UInventoryItem* Small = A.Inventory->AddItem(ChargedSource(2), FHhAxialCoord(1, -1));
	UInventoryItem* Aside = A.Inventory->AddItem(ChargedSource(5), FHhAxialCoord(-2, 2));
	// A weapon receiver in the shield slot: fed, but never charged on its own.
	const UInventoryItem* Receiver = A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Receiver), ReceiverSlots::GetLocation(EReceiverSlot::Shield));

	PowerSourceCharge::SpendForUse(*Grid, *Receiver);
	TestEqual(TEXT("Every feeding source pays 1 charge (R8)"), Big->GetCharge(), 2);
	TestEqual(TEXT("... the small one too"), Small->GetCharge(), 1);
	TestEqual(TEXT("A source not feeding the receiver keeps its charges"), Aside->GetCharge(), 5);

	PowerSourceCharge::SpendForUse(*Grid, *Receiver);
	TestEqual(TEXT("Small empty"), Small->GetCharge(), 0);
	TestFalse(TEXT("An empty source switches off (R2)"), Grid->IsItemPowered(Small));
	PowerSourceCharge::SpendForUse(*Grid, *Receiver);
	TestEqual(TEXT("A source switched off pays nothing more"), Small->GetCharge(), 0);
	TestEqual(TEXT("Big paid its last"), Big->GetCharge(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesChargeFillTest, "TypicalShooter.PowerSources.Charge.FillSources", ShootingTest::Flags)
bool FPowerSourcesChargeFillTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesChargeTest;
	InventoryCoreTest::FFixture F;
	UInventoryItem* Small = F.Inventory->AddItem(ChargedSource(4), FHhAxialCoord(0, 0));
	UInventoryItem* Big = F.Inventory->AddItem(ChargedSource(10), FHhAxialCoord(1, 0));
	UInventoryItem* Receiver = F.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Receiver), FHhAxialCoord(-1, 0));
	Small->SetCharge(1);
	Big->SetCharge(0);

	PowerSourceCharge::FillSources(*F.Inventory);
	TestEqual(TEXT("Every source with charges is full again (the starting loadout, R16)"), Small->GetCharge(), 4);
	TestEqual(TEXT("... the empty one too"), Big->GetCharge(), 10);
	TestEqual(TEXT("Receivers are left alone"), Receiver->GetCharge(), 0);
	return true;
}

#endif

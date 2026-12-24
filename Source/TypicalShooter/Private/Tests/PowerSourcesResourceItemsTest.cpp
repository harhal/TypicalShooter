// Battery and soul items (power sources R4b, R4c, R6): an energy converter discharges charged batteries from anywhere in
// the inventory (they stay, discharged), a soul converter destroys souls; both wait until there are enough.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/InventoryTestFixture.h"
#include "Tests/PowerSourcesTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesBatteryItemTest, "TypicalShooter.PowerSources.Resource.BatteryItem", ShootingTest::Flags)
bool FPowerSourcesBatteryItemTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesTest;
	InventoryCoreTest::FFixture F;
	UInventoryComponent* Container = NewObject<UInventoryComponent>(F.World->SpawnActor<AActor>());
	Container->SetGridRadius(2);
	Container->RegisterComponent();

	UInventoryItem* Battery = F.Inventory->AddItem(ResourceItem(EPowerResourceKind::Battery), FHhAxialCoord(0, 0));
	TestTrue(TEXT("A new battery is charged (R6)"), PowerResource::IsChargedBattery(Battery));
	UInventoryItem* Soul = F.Inventory->AddItem(ResourceItem(EPowerResourceKind::Soul), FHhAxialCoord(1, 0));
	TestFalse(TEXT("A soul is no battery"), PowerResource::IsChargedBattery(Soul));
	TestTrue(TEXT("... but a soul"), PowerResource::IsOfKind(Soul, EPowerResourceKind::Soul));

	Battery->SetCharge(0);
	F.Inventory->TransferItem(Battery, Container, FHhAxialCoord(0, 0));
	TestFalse(TEXT("A discharged battery stays discharged when moved (R6)"), PowerResource::IsChargedBattery(Container->GetItemAt(FHhAxialCoord(0, 0))));
	TestTrue(TEXT("... and is still a battery"), PowerResource::IsOfKind(Container->GetItemAt(FHhAxialCoord(0, 0)), EPowerResourceKind::Battery));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesRefillBatteryTest, "TypicalShooter.PowerSources.Refill.Battery", ShootingTest::Flags)
bool FPowerSourcesRefillBatteryTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesTest;
	const ShootingTest::FWorldFixture F(true);
	const FRefillFixture A(F);
	UInventoryItem* Source = A.Inventory->AddItem(ItemConverter(EPowerSourceRefill::Battery, 4, 2), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Battery), FHhAxialCoord(2, -2));
	UInventoryItem* Empty = A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Battery), FHhAxialCoord(-2, 2));
	Empty->SetCharge(0);

	Source->SetCharge(0);
	TestTrue(TEXT("One charged battery of two needed: it waits (R4b)"), A.Refill->IsWaiting(Source));
	TestEqual(TEXT("... taking nothing"), A.Count(EPowerResourceKind::Battery, true), 1);

	A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Battery), FHhAxialCoord(0, 2));
	TestTrue(TEXT("A second charged battery anywhere in the inventory starts it"), A.Refill->IsRefilling(Source));
	TestEqual(TEXT("Both charged batteries are discharged"), A.Count(EPowerResourceKind::Battery, true), 0);
	TestEqual(TEXT("... and stay in the inventory (R4b)"), A.Count(EPowerResourceKind::Battery), 3);
	TestEqual(TEXT("Health is not touched"), A.Health(), 100.f);
	F.Tick(1.1f);
	TestEqual(TEXT("Full after the refill time"), Source->GetCharge(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesRefillSoulTest, "TypicalShooter.PowerSources.Refill.Soul", ShootingTest::Flags)
bool FPowerSourcesRefillSoulTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesTest;
	const ShootingTest::FWorldFixture F(true);
	const FRefillFixture A(F);
	UInventoryItem* Source = A.Inventory->AddItem(ItemConverter(EPowerSourceRefill::Soul, 6, 2), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Soul), FHhAxialCoord(2, -2));
	A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Battery), FHhAxialCoord(-2, 2));

	Source->SetCharge(0);
	TestTrue(TEXT("One soul of two needed: it waits (R4c)"), A.Refill->IsWaiting(Source));
	A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Soul), FHhAxialCoord(0, 2));
	A.Inventory->AddItem(ResourceItem(EPowerResourceKind::Soul), FHhAxialCoord(1, 1));
	TestTrue(TEXT("Enough souls: it refills"), A.Refill->IsRefilling(Source));
	TestEqual(TEXT("Two souls are destroyed, one is left (R4c)"), A.Count(EPowerResourceKind::Soul), 1);
	TestEqual(TEXT("Batteries are no souls: untouched"), A.Count(EPowerResourceKind::Battery, true), 1);
	F.Tick(1.1f);
	TestEqual(TEXT("Full after the refill time"), Source->GetCharge(), 6);
	return true;
}

#endif

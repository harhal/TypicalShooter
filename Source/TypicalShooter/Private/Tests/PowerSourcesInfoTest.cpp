// What the inventory UI says about charges (power sources R6, R15): the info panel's power line has a receiver's stored
// charge (weapon rounds, a charged / empty grenade or shield), batteries and souls get a type line and a battery its
// state, and a discharged battery's icon is dimmed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/InventoryTestFixture.h"
#include "Tests/PowerSourcesTestFixture.h"
#include "UI/PowerGrid/PowerGridDisplay.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesInfoReceiverTest, "TypicalShooter.PowerSources.Info.ReceiverCharge", InventoryCoreTest::Flags)
bool FPowerSourcesInfoReceiverTest::RunTest(const FString& Parameters)
{
	InventoryCoreTest::FFixture F;
	UPowerGridComponent* Grid = NewObject<UPowerGridComponent>(F.Actor);
	Grid->RegisterComponent();
	FInventoryItemManifest WeaponManifest = PowerGridTest::Manifest(EPowerItemType::Receiver);
	WeaponManifest.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver.MagazineSize = 12;
	UInventoryItem* Weapon = F.Inventory->AddItem(WeaponManifest, FHhAxialCoord(0, 0));
	UInventoryItem* Grenade = F.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), FHhAxialCoord(1, 0));

	Weapon->SetCharge(8);
	const FString WeaponLine = PowerGridDisplay::DescribeItem(*Weapon, Grid).PowerText.ToString();
	TestTrue(FString::Printf(TEXT("Weapon power line has its rounds (%s)"), *WeaponLine), WeaponLine.Contains(TEXT("rounds 8/12")));
	FString GrenadeLine = PowerGridDisplay::DescribeItem(*Grenade, Grid).PowerText.ToString();
	TestTrue(FString::Printf(TEXT("An uncharged grenade says so (%s)"), *GrenadeLine), GrenadeLine.Contains(TEXT("empty")));
	Grenade->SetCharge(1);
	GrenadeLine = PowerGridDisplay::DescribeItem(*Grenade, Grid).PowerText.ToString();
	TestTrue(FString::Printf(TEXT("A charged one too (%s)"), *GrenadeLine), GrenadeLine.Contains(TEXT("charged")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesInfoBatteryTest, "TypicalShooter.PowerSources.Info.Battery", InventoryCoreTest::Flags)
bool FPowerSourcesInfoBatteryTest::RunTest(const FString& Parameters)
{
	InventoryCoreTest::FFixture F;
	UInventoryItem* Battery = F.Inventory->AddItem(PowerSourcesTest::ResourceItem(EPowerResourceKind::Battery), FHhAxialCoord(0, 0));
	UInventoryItem* Soul = F.Inventory->AddItem(PowerSourcesTest::ResourceItem(EPowerResourceKind::Soul), FHhAxialCoord(1, 0));

	FItemPowerInfo Info = PowerGridDisplay::DescribeItem(*Battery, nullptr);
	TestEqual(TEXT("Battery type line"), Info.TypeText.ToString(), FString(TEXT("Battery")));
	TestEqual(TEXT("A new battery is charged (R6)"), Info.PowerText.ToString(), FString(TEXT("Charged")));
	const FLinearColor ChargedTint = Battery->GetItemIcon().TintColor.GetSpecifiedColor();
	Battery->SetCharge(0);
	TestEqual(TEXT("Discharged"), PowerGridDisplay::DescribeItem(*Battery, nullptr).PowerText.ToString(), FString(TEXT("Discharged")));
	const FLinearColor DischargedTint = Battery->GetItemIcon().TintColor.GetSpecifiedColor();
	TestTrue(TEXT("A discharged battery's icon is dimmed (R6)"), DischargedTint.GetLuminance() < ChargedTint.GetLuminance());

	Info = PowerGridDisplay::DescribeItem(*Soul, nullptr);
	TestEqual(TEXT("Soul type line"), Info.TypeText.ToString(), FString(TEXT("Soul")));
	TestTrue(TEXT("A soul has no state line"), Info.PowerText.IsEmpty());
	return true;
}

#endif

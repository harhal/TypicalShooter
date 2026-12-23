// Stored charge of a receiver (power sources R7, R8): an uncharged receiver in its slot charges as soon as it is
// powered, every working source feeding it paying 1 charge; without power it waits and charges once power is back.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverChargeComponent.h"
#include "Tests/PowerSourcesTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace PowerSourcesReceiverChargeTest
{
	struct FChargeFixture : PowerGridTest::FArmed
	{
		UPowerGridComponent* Grid = nullptr;

		explicit FChargeFixture(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Grid = Character->FindComponentByClass<UPowerGridComponent>();
		}
	};

	/** Charged source without refill: what it pays stays visible. */
	FInventoryItemManifest Source(const int32 Capacity, const int32 Power = 1)
	{
		FInventoryItemManifest Result = PowerSourcesTest::Converter(EPowerSourceRefill::None, Capacity);
		Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source.Power = Power;
		return Result;
	}

	FInventoryItemManifest Receiver(const int32 RequiredPower = 1, const EReceiverSlot Type = EReceiverSlot::Weapon)
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Receiver, {}, Type);
		FPowerReceiverParams& Params = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Params.RequiredPower = RequiredPower;
		// One use per charge, loaded at once: the charging rule alone (magazines: PowerSources.Magazine).
		Params.MagazineSize = 1;
		Params.ReloadTime = 0.f;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesReceiverChargeTest, "TypicalShooter.PowerSources.ReceiverCharge.FromFeedingSources", ShootingTest::Flags)
bool FPowerSourcesReceiverChargeTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesReceiverChargeTest;
	const ShootingTest::FWorldFixture F(true);
	const FChargeFixture A(F);
	UInventoryItem* Big = A.Inventory->AddItem(Source(3), FHhAxialCoord(0, 0));
	UInventoryItem* Small = A.Inventory->AddItem(Source(2), FHhAxialCoord(1, -1));
	UInventoryItem* Aside = A.Inventory->AddItem(Source(5), FHhAxialCoord(-2, 2));

	UInventoryItem* Weapon = A.Inventory->AddItem(Receiver(), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	TestEqual(TEXT("Powered in its slot, an uncharged receiver charges at once (R8)"), Weapon->GetCharge(), 1);
	TestEqual(TEXT("Every feeding source pays 1 (R8)"), Big->GetCharge(), 2);
	TestEqual(TEXT("... the small one too"), Small->GetCharge(), 1);
	TestEqual(TEXT("A source not feeding it pays nothing"), Aside->GetCharge(), 5);

	Weapon->SetCharge(0);
	TestEqual(TEXT("Used up, it charges again"), Weapon->GetCharge(), 1);
	TestEqual(TEXT("Small gave its last charge and is off"), Small->GetCharge(), 0);
	TestFalse(TEXT("... off"), A.Grid->IsItemPowered(Small));

	Weapon->SetCharge(0);
	TestEqual(TEXT("Big alone still powers it: charged"), Weapon->GetCharge(), 1);
	TestEqual(TEXT("Small, off, pays nothing"), Small->GetCharge(), 0);
	TestEqual(TEXT("Big paid its last"), Big->GetCharge(), 0);

	Weapon->SetCharge(0);
	TestEqual(TEXT("No power: it waits uncharged (R8)"), Weapon->GetCharge(), 0);
	Big->SetCharge(3);
	TestEqual(TEXT("Power back: it charges by itself"), Weapon->GetCharge(), 1);
	TestEqual(TEXT("... paying"), Big->GetCharge(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesReceiverChargeSlotTest, "TypicalShooter.PowerSources.ReceiverCharge.OnlyWorkingInSlot", ShootingTest::Flags)
bool FPowerSourcesReceiverChargeSlotTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesReceiverChargeTest;
	const ShootingTest::FWorldFixture F(true);
	const FChargeFixture A(F);
	UInventoryItem* Core = A.Inventory->AddItem(Source(5, 2), FHhAxialCoord(0, 0));

	UInventoryItem* Weak = A.Inventory->AddItem(Receiver(3), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	TestEqual(TEXT("Underpowered (2 of 3): not charged"), Weak->GetCharge(), 0);
	UInventoryItem* Misplaced = A.Inventory->AddItem(Receiver(1, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestEqual(TEXT("Out of its own slot: not charged"), Misplaced->GetCharge(), 0);
	UInventoryItem* Loose = A.Inventory->AddItem(Receiver(), FHhAxialCoord(1, -1));
	TestEqual(TEXT("A new receiver is uncharged and stays so powered outside a slot"), Loose->GetCharge(), 0);
	TestEqual(TEXT("Nobody paid"), Core->GetCharge(), 5);

	A.Inventory->MoveItem(Misplaced, ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	TestEqual(TEXT("Moved into its slot: charged"), Misplaced->GetCharge(), 1);
	TestEqual(TEXT("... for 1 charge"), Core->GetCharge(), 4);

	UInventoryComponent* Container = NewObject<UInventoryComponent>(F.World->SpawnActor<AActor>());
	Container->SetGridRadius(2);
	Container->RegisterComponent();
	A.Inventory->TransferItem(Misplaced, Container, FHhAxialCoord(0, 0));
	UInventoryItem* Stored = Container->GetItemAt(FHhAxialCoord(0, 0));
	TestEqual(TEXT("The stored charge moves with the receiver"), Stored ? Stored->GetCharge() : -1, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesReceiverChargeOnCharacterTest, "TypicalShooter.PowerSources.ReceiverCharge.OnCharacter", ShootingTest::Flags)
bool FPowerSourcesReceiverChargeOnCharacterTest::RunTest(const FString& Parameters)
{
	TestNotNull(TEXT("The character charges its receivers"), GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UReceiverChargeComponent>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesReceiverKeepsAbilityTest, "TypicalShooter.PowerSources.ReceiverCharge.KeepsAbility", ShootingTest::Flags)
bool FPowerSourcesReceiverKeepsAbilityTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesReceiverChargeTest;
	const ShootingTest::FWorldFixture F(true);
	const FChargeFixture A(F);
	UInventoryItem* Core = A.Inventory->AddItem(Source(1), FHhAxialCoord(0, 0));
	UInventoryItem* Weapon = A.Inventory->AddItem(Receiver(), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));

	TestEqual(TEXT("The receiver took the last charge of its only source"), Core->GetCharge(), 0);
	TestFalse(TEXT("... so it is unpowered"), A.Grid->IsItemPowered(Weapon));
	TestTrue(TEXT("Charged, it keeps its ability without power (R9)"), A.Grid->GetUsableReceiver(EReceiverSlot::Weapon) == Weapon);
	TestNotNull(TEXT("... the attack is granted"), A.FindSpec(EAttackInputID::PrimaryAttack));

	Weapon->SetCharge(0);
	TestNull(TEXT("Neither powered nor charged: no ability"), A.FindSpec(EAttackInputID::PrimaryAttack));

	Core->SetCharge(1);
	TestNotNull(TEXT("Power back: charged again, the ability is back"), A.FindSpec(EAttackInputID::PrimaryAttack));
	A.Inventory->MoveItem(Weapon, FHhAxialCoord(1, -1));
	TestNull(TEXT("A charged receiver out of its slot grants nothing"), A.FindSpec(EAttackInputID::PrimaryAttack));
	return true;
}

#endif

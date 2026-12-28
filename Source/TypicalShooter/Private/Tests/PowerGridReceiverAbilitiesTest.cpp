// Receiver abilities: the active weapon receiver grants its attack on the primary button, only in the weapon slot;
// grenade and shield receivers grant theirs on the grenade / shield buttons (power grid R5, R6a; receiver
// abilities R1-R3, R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/PowerGridTestFixture.h"
#include "ItemBuild/ItemBuildComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReceiverGrantsAbilityTest, "TypicalShooter.PowerGrid.Receivers.GrantsSlotAbility", ShootingTest::Flags)
bool FReceiverGrantsAbilityTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridTest;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	TestEqual(TEXT("No receivers: no abilities (R6a)"), A.Asc->GetActivatableAbilities().Num(), 0);

	UInventoryItem* Source = A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	UInventoryItem* Receiver = A.Inventory->AddItem(Manifest(EPowerItemType::Receiver), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	const FGameplayAbilitySpec* Primary = A.FindSpec(EAttackInputID::PrimaryAttack);
	if (TestNotNull(TEXT("Powered receiver in the primary slot grants its ability on the primary button (R5)"), Primary))
	{
		TestTrue(TEXT("... as the primary attack"), A.SlotOf(Primary) == TOptional<EAttackSlot>(EAttackSlot::Primary));
		TestTrue(TEXT("... sourced from the receiver item"), Primary->SourceObject.Get() == Receiver);
	}
	TestEqual(TEXT("Exactly one ability"), A.Asc->GetActivatableAbilities().Num(), 1);

	A.Inventory->MoveItem(Receiver, ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestNull(TEXT("Leaving the slot takes the primary ability away"), A.FindSpec(EAttackInputID::PrimaryAttack));
	TestEqual(TEXT("A weapon in the grenade slot grants nothing (receiver abilities R2)"), A.Asc->GetActivatableAbilities().Num(), 0);

	A.Inventory->MoveItem(Receiver, FHhAxialCoord(0, 1));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	TestNotNull(TEXT("A grenade receiver grants its ability on the grenade button (receiver abilities R5)"), A.FindSpec(EAttackInputID::Grenade));
	TestNotNull(TEXT("A shield receiver grants its ability on the shield button (receiver abilities R5)"), A.FindSpec(EAttackInputID::Shield));

	A.Inventory->MoveItem(Receiver, ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	TestNotNull(TEXT("Back in the weapon slot: the primary attack again"), A.FindSpec(EAttackInputID::PrimaryAttack));

	A.Inventory->RemoveItem(Source);
	TestEqual(TEXT("Unpowered, the charged receivers keep their abilities (power sources R9)"), A.Asc->GetActivatableAbilities().Num(), 3);
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : A.Inventory->GetPlacedItems())
	{
		Placed.Key->SetCharge(0);
	}
	TestEqual(TEXT("Unpowered and uncharged, a receiver grants nothing (R6)"), A.Asc->GetActivatableAbilities().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReceiverYieldsTest, "TypicalShooter.PowerGrid.Receivers.OnlyGrenadesBesideItemBuilds", ShootingTest::Flags)
bool FReceiverYieldsTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridTest;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	NewObject<UItemBuildComponent>(A.Character)->RegisterComponent();
	A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestNull(TEXT("The owner's weapons come from the item builds (ItemUpgrades R3)"), A.FindSpec(EAttackInputID::PrimaryAttack));
	TestNull(TEXT("... and so do the shields: none to raise (ItemUpgrades R23)"), A.FindSpec(EAttackInputID::Shield));
	TestNotNull(TEXT("The grenade still comes from its receiver"), A.FindSpec(EAttackInputID::Grenade));
	return true;
}

#endif

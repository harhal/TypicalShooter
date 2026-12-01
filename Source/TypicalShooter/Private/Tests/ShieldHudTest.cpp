// HUD text of the grenade and shield slots (receiver abilities R19): for each working grenade / shield receiver its
// state - ready, cooling down (seconds left), or a raised shield's capacity and time.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/ShootingTags.h"
#include "Tests/PowerGridTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldHudTextTest, "TypicalShooter.Shield.HudText", ShootingTest::Flags)
bool FShieldHudTextTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridTest;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	UShieldComponent* Shield = NewObject<UShieldComponent>(A.Character);
	Shield->RegisterComponent();
	UReceiverCooldownsComponent* Cooldowns = NewObject<UReceiverCooldownsComponent>(A.Character);
	Cooldowns->RegisterComponent();
	auto Text = [&A]() { return ReceiverStatusDisplay::GetText(*A.Character).ToString(); };

	TestEqual(TEXT("No grenade or shield receiver: nothing"), Text(), FString());

	A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestEqual(TEXT("A working grenade receiver is shown ready"), Text(), FString(TEXT("Grenade: ready")));

	Cooldowns->StartCooldown(EReceiverSlot::Grenade, 3.f);
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	TestEqual(TEXT("Cooldowns show the seconds left (R19)"), Text(), FString(TEXT("Grenade: 3.0 s\nShield: ready")));

	FShieldSnapshot Raised;
	Raised.Capacity = 40.f;
	Raised.Duration = 2.f;
	Raised.Behavior = FShieldParams().Behavior;
	Shield->Raise(Raised);
	Shield->Absorb([] { FShotDamage Damage; Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 15.f); return Damage; }());
	TestEqual(TEXT("A raised shield shows its capacity and time (R19)"), Text(), FString(TEXT("Grenade: 3.0 s\nShield: 25/40, 2.0 s")));
	return true;
}

#endif

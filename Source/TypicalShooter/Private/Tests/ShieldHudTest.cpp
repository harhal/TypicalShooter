// HUD state of the grenade and shield slots (receiver abilities R19): ready, cooling down, or a raised shield's capacity.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/ShootingTags.h"
#include "Tests/PowerGridTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldHudStateTest, "TypicalShooter.Shield.HudState", ShootingTest::Flags)
bool FShieldHudStateTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridTest;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	UShieldComponent* Shield = NewObject<UShieldComponent>(A.Character);
	Shield->RegisterComponent();
	UReceiverCooldownsComponent* Cooldowns = A.Character->FindComponentByClass<UReceiverCooldownsComponent>();
	auto Status = [&A](const EReceiverSlot Slot) { return ReceiverStatusDisplay::GetStatus(*A.Character, Slot); };

	TestTrue(TEXT("No grenade or shield receiver: nothing"), Status(EReceiverSlot::Grenade).State == EReceiverSlotState::Hidden
		&& Status(EReceiverSlot::Shield).State == EReceiverSlotState::Hidden);

	A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestTrue(TEXT("A working grenade receiver is shown ready"), Status(EReceiverSlot::Grenade).State == EReceiverSlotState::Ready);

	Cooldowns->StartCooldown(EReceiverSlot::Grenade, 3.f);
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	TestTrue(TEXT("A cooldown fills over its duration (R19)"), Status(EReceiverSlot::Grenade).State == EReceiverSlotState::Cooldown
		&& FMath::IsNearlyEqual(Status(EReceiverSlot::Grenade).FillRate, 1.f / 3.f));
	TestTrue(TEXT("... the other slot stays ready"), Status(EReceiverSlot::Shield).State == EReceiverSlotState::Ready);

	FShieldSnapshot Raised;
	Raised.Capacity = 40.f;
	Raised.Duration = 2.f;
	Raised.Behavior = FShieldParams().Behavior;
	Shield->Raise(Raised);
	Shield->Absorb([] { FShotDamage Damage; Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 15.f); return Damage; }());
	TestTrue(TEXT("A raised shield shows the capacity left (R19)"), Status(EReceiverSlot::Shield).State == EReceiverSlotState::Active
		&& FMath::IsNearlyEqual(Status(EReceiverSlot::Shield).Fraction, 25.f / 40.f));
	return true;
}

#endif

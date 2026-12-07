// Grenade / shield slots as bars in the HUD (Docs/Features/HudStyle.md R4, R2): the slot status (hidden / ready /
// cooling down / raised shield) with the bar fill, its colour, and the ammo counter building one bar per slot.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/ShootingTags.h"
#include "SlateTreeTestUtils.h"
#include "Tests/PowerGridTestFixture.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "UI/Widget/AmmoCounterWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleSlotBarsTest, "TypicalShooter.HudStyle.SlotBars", ShootingTest::Flags)
bool FHudStyleSlotBarsTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridTest;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	UShieldComponent* Shield = NewObject<UShieldComponent>(A.Character);
	Shield->RegisterComponent();
	UReceiverCooldownsComponent* Cooldowns = A.Character->FindComponentByClass<UReceiverCooldownsComponent>();
	auto Status = [&A](const EReceiverSlot Slot) { return ReceiverStatusDisplay::GetStatus(*A.Character, Slot); };

	TestEqual(TEXT("No grenade receiver: hidden"), Status(EReceiverSlot::Grenade).State, EReceiverSlotState::Hidden);

	A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	TestEqual(TEXT("Ready grenade"), Status(EReceiverSlot::Grenade).State, EReceiverSlotState::Ready);
	TestEqual(TEXT("Ready: full bar"), Status(EReceiverSlot::Grenade).Fraction, 1.f);

	Cooldowns->StartCooldown(EReceiverSlot::Grenade, 4.f);
	TestEqual(TEXT("Cooling down"), Status(EReceiverSlot::Grenade).State, EReceiverSlotState::Cooldown);
	TestEqual(TEXT("Cooldown just started: empty bar"), Status(EReceiverSlot::Grenade).Fraction, 0.f, 0.01f);
	F.Tick(1.f);
	TestEqual(TEXT("Bar refills with the cooldown"), Status(EReceiverSlot::Grenade).Fraction, 0.25f, 0.05f);

	FShieldSnapshot Raised;
	Raised.Capacity = 40.f;
	Raised.Duration = 2.f;
	Raised.Behavior = FShieldParams().Behavior;
	Shield->Raise(Raised);
	Shield->Absorb([] { FShotDamage Damage; Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f); return Damage; }());
	TestEqual(TEXT("Raised shield"), Status(EReceiverSlot::Shield).State, EReceiverSlotState::Active);
	TestEqual(TEXT("Raised shield: bar = capacity left"), Status(EReceiverSlot::Shield).Fraction, 0.75f, 0.01f);

	TestEqual(TEXT("Ready: player colour"), HudColors::ForReceiverSlot(EReceiverSlotState::Ready), HudStyle::Color(EHudColor::Player));
	TestEqual(TEXT("Cooldown: danger"), HudColors::ForReceiverSlot(EReceiverSlotState::Cooldown), HudStyle::Color(EHudColor::Danger));
	TestEqual(TEXT("Raised: text colour"), HudColors::ForReceiverSlot(EReceiverSlotState::Active), HudStyle::Color(EHudColor::Text));

	TArray<TSharedRef<SWidget>> Bars;
	SlateTreeTestUtils::CollectOfType(NewObject<UAmmoCounterWidget>()->TakeWidget(), TEXT("SProgressBar"), Bars);
	TestEqual(TEXT("Power counter without a pawn: a bar for the weapon, the grenade and the shield, no sources"), Bars.Num(), 3);
	return true;
}

#endif

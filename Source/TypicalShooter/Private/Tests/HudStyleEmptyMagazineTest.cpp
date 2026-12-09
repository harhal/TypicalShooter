// HUD weapon row with an empty magazine (Docs/Features/HudStyle.md R2): "0/12" and its bar in the danger colour, a
// loaded magazine in the player colour.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UI/Slate/ReceiverSlotBars.h"
#include "UI/Style/HudStyle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleEmptyMagazineTest, "TypicalShooter.HudStyle.EmptyMagazine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleEmptyMagazineTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SReceiverSlotBars> Bars = SNew(SReceiverSlotBars);
	FReceiverSlotStatus Status;
	Status.State = EReceiverSlotState::Ready;
	Status.Fraction = 1.f;
	Status.Magazine = 12;

	Status.Rounds = 5;
	Bars->SetSlot(EReceiverSlot::Weapon, Status);
	TestEqual(TEXT("Loaded: player colour"), Bars->GetColor(EReceiverSlot::Weapon).GetSpecifiedColor(), HudStyle::Color(EHudColor::Player));

	Status.Rounds = 0;
	Bars->SetSlot(EReceiverSlot::Weapon, Status);
	TestEqual(TEXT("Empty: the count is shown"), Bars->GetStatusText(EReceiverSlot::Weapon).ToString(), FString(TEXT("0/12")));
	TestEqual(TEXT("Empty: danger colour"), Bars->GetColor(EReceiverSlot::Weapon).GetSpecifiedColor(), HudStyle::Color(EHudColor::Danger));

	FReceiverSlotStatus Grenade;
	Grenade.State = EReceiverSlotState::Ready;
	Grenade.Fraction = 1.f;
	Bars->SetSlot(EReceiverSlot::Grenade, Grenade);
	TestEqual(TEXT("No magazine (grenade): player colour"), Bars->GetColor(EReceiverSlot::Grenade).GetSpecifiedColor(), HudStyle::Color(EHudColor::Player));
	return true;
}

#endif

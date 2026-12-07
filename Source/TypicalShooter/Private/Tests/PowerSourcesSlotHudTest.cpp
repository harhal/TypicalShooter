// HUD of the receiver slots with stored charges (power sources R14): the weapon row shows the magazine (rounds / size,
// reload progress, no power), the grenade / shield rows tell a cooldown from a missing power supply.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverStatusDisplay.h"
#include "Tests/PowerSourcesTestFixture.h"
#include "UI/CombatHud/ReceiverSlots_Presenter.h"
#include "UI/Slate/ReceiverSlotBars.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"

namespace PowerSourcesSlotHudTest
{
	FInventoryItemManifest Receiver(const EReceiverSlot Type, const int32 Magazine = 1, const float ReloadTime = 0.f)
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Receiver, {}, Type);
		FPowerReceiverParams& Params = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Params.MagazineSize = Magazine;
		Params.ReloadTime = ReloadTime;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesSlotHudStatusTest, "TypicalShooter.PowerSources.Hud.ReceiverSlots", ShootingTest::Flags)
bool FPowerSourcesSlotHudStatusTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesSlotHudTest;
	const ShootingTest::FWorldFixture F(true);
	const PowerGridTest::FArmed A(F);
	auto Status = [&A](const EReceiverSlot Slot) { return ReceiverStatusDisplay::GetStatus(*A.Character, Slot); };
	UInventoryItem* Core = A.Inventory->AddItem(PowerSourcesTest::Converter(EPowerSourceRefill::None, 2), FHhAxialCoord(0, 0));

	TestTrue(TEXT("No weapon: hidden"), Status(EReceiverSlot::Weapon).State == EReceiverSlotState::Hidden);
	UInventoryItem* Gun = A.Inventory->AddItem(Receiver(EReceiverSlot::Weapon, 4, 1.f), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	FReceiverSlotStatus Weapon = Status(EReceiverSlot::Weapon);
	TestTrue(TEXT("Reloading: a cooldown filling at 1 / reload time"), Weapon.State == EReceiverSlotState::Cooldown
		&& Weapon.Fraction == 0.f && FMath::IsNearlyEqual(Weapon.FillRate, 1.f));
	TestEqual(TEXT("... the magazine size is known"), Weapon.Magazine, 4);
	F.Tick(1.1f);
	Gun->SetCharge(3);
	Weapon = Status(EReceiverSlot::Weapon);
	TestTrue(TEXT("Loaded: ready, the bar is the rounds left"), Weapon.State == EReceiverSlotState::Ready
		&& Weapon.Rounds == 3 && Weapon.Magazine == 4 && FMath::IsNearlyEqual(Weapon.Fraction, 0.75f));

	A.Inventory->AddItem(Receiver(EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestEqual(TEXT("The grenade took the source's last charge"), Core->GetCharge(), 0);
	TestTrue(TEXT("Charged grenade: ready"), Status(EReceiverSlot::Grenade).State == EReceiverSlotState::Ready);
	UInventoryItem* Grenade = A.Inventory->GetItemAt(ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	Grenade->SetCharge(0);
	TestTrue(TEXT("Uncharged without power: no power, not hidden (R14)"), Status(EReceiverSlot::Grenade).State == EReceiverSlotState::NoPower);
	Gun->SetCharge(0);
	TestTrue(TEXT("Empty weapon without power: no power"), Status(EReceiverSlot::Weapon).State == EReceiverSlotState::NoPower);
	TestTrue(TEXT("The text says it"), ReceiverStatusDisplay::GetText(*A.Character).ToString().Contains(TEXT("Grenade: no power")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesSlotHudViewTest, "TypicalShooter.PowerSources.Hud.ReceiverSlotRows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPowerSourcesSlotHudViewTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SReceiverSlotBars> View = SNew(SReceiverSlotBars);
	FReceiverSlotStatus Loaded;
	Loaded.State = EReceiverSlotState::Ready;
	Loaded.Rounds = 8;
	Loaded.Magazine = 12;
	FReceiverSlotStatus Reload;
	Reload.State = EReceiverSlotState::Cooldown;
	FReceiverSlotStatus NoPower;
	NoPower.State = EReceiverSlotState::NoPower;

	TestEqual(TEXT("The presenter shows the weapon first"), UReceiverSlots_Presenter::GetShownSlots()[0], EReceiverSlot::Weapon);
	View->SetSlot(EReceiverSlot::Weapon, Loaded);
	TestEqual(TEXT("Weapon: rounds / magazine"), View->GetStatusText(EReceiverSlot::Weapon).ToString(), FString(TEXT("8/12")));
	View->SetSlot(EReceiverSlot::Weapon, Reload);
	TestEqual(TEXT("Weapon reloading"), View->GetStatusText(EReceiverSlot::Weapon).ToString(), FString(TEXT("RELOAD")));
	View->SetSlot(EReceiverSlot::Grenade, NoPower);
	TestEqual(TEXT("No power"), View->GetStatusText(EReceiverSlot::Grenade).ToString(), FString(TEXT("NO POWER")));
	TestTrue(TEXT("... shown"), View->GetRowVisibility(EReceiverSlot::Grenade) != EVisibility::Collapsed);
	TestEqual(TEXT("No power: danger colour"), HudColors::ForReceiverSlot(EReceiverSlotState::NoPower), HudStyle::Color(EHudColor::Danger));
	return true;
}

#endif

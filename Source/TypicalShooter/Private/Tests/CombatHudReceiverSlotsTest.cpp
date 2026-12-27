// Grenade / shield bars in MVP (Docs/Features/HudStyle.md, iteration 16): UReceiverSlotsStatusComponent is the model
// (IReceiverSlots_Model) - it fires on power grid, cooldown and shield changes and when a cooldown ends;
// UReceiverSlots_Presenter pushes both slots into an IReceiverSlots_View; SReceiverSlotBars draws them and advances a
// cooldown's fill by itself between pushes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/ReceiverSlotsStatusComponent.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/ShootingTags.h"
#include "Tests/PowerGridTestFixture.h"
#include "UI/CombatHud/ReceiverSlots_Presenter.h"
#include "UObject/StrongObjectPtr.h"
#include "UI/CombatHud/ReceiverSlots_View.h"
#include "UI/Slate/ReceiverSlotBars.h"
#include "UI/Style/HudColors.h"

namespace CombatHudReceiverSlotsTest
{
	struct FFakeView : IReceiverSlots_View
	{
		TMap<EReceiverSlot, FReceiverSlotStatus> Shown;
		int32 Pushes = 0;
		virtual void SetSlot(const EReceiverSlot Slot, const FReceiverSlotStatus& Status) override
		{
			Shown.Add(Slot, Status);
			++Pushes;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudReceiverSlotsTest, "TypicalShooter.CombatHud.ReceiverSlots", ShootingTest::Flags)
bool FCombatHudReceiverSlotsTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridTest;
	using CombatHudReceiverSlotsTest::FFakeView;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	UShieldComponent* Shield = NewObject<UShieldComponent>(A.Character);
	Shield->RegisterComponent();
	UReceiverCooldownsComponent* Cooldowns = A.Character->FindComponentByClass<UReceiverCooldownsComponent>();
	UReceiverSlotsStatusComponent* Model = NewObject<UReceiverSlotsStatusComponent>(A.Character);
	Model->RegisterComponent();

	const TSharedRef<FFakeView> View = MakeShared<FFakeView>();
	// Ticking the world may collect garbage; nothing else references the presenter.
	const TStrongObjectPtr<UReceiverSlots_Presenter> Presenter(NewObject<UReceiverSlots_Presenter>());
	Presenter->SetView(View);
	TestEqual(TEXT("No model: grenade hidden"), View->Shown.FindRef(EReceiverSlot::Grenade).State, EReceiverSlotState::Hidden);
	TestEqual(TEXT("No model: shield hidden"), View->Shown.FindRef(EReceiverSlot::Shield).State, EReceiverSlotState::Hidden);

	Presenter->SetModel(Model);
	A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	TestEqual(TEXT("Power grid change pushed: grenade ready"), View->Shown.FindRef(EReceiverSlot::Grenade).State, EReceiverSlotState::Ready);

	Cooldowns->StartCooldown(EReceiverSlot::Grenade, 4.f);
	const FReceiverSlotStatus Cooling = View->Shown.FindRef(EReceiverSlot::Grenade);
	TestEqual(TEXT("Cooldown pushed"), Cooling.State, EReceiverSlotState::Cooldown);
	TestEqual(TEXT("Cooldown starts empty"), Cooling.Fraction, 0.f, 0.01f);
	TestEqual(TEXT("Cooldown fill rate = 1 / duration"), Cooling.FillRate, 0.25f, 0.001f);
	F.Tick(4.2f);
	TestEqual(TEXT("End of the cooldown pushed: ready"), View->Shown.FindRef(EReceiverSlot::Grenade).State, EReceiverSlotState::Ready);

	FShieldSnapshot Raised;
	Raised.Capacity = 40.f;
	Raised.Duration = 5.f;
	Raised.Behavior = FShieldParams().Behavior;
	Shield->Raise(Raised);
	TestEqual(TEXT("Raised shield pushed"), View->Shown.FindRef(EReceiverSlot::Shield).State, EReceiverSlotState::Active);
	Shield->Absorb([] { FShotDamage Damage; Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f); return Damage; }());
	TestEqual(TEXT("Absorbed damage pushed"), View->Shown.FindRef(EReceiverSlot::Shield).Fraction, 0.75f, 0.01f);

	Presenter->SetModel(nullptr);
	const int32 Pushes = View->Pushes;
	Cooldowns->StartCooldown(EReceiverSlot::Grenade, 1.f);
	TestEqual(TEXT("Old model no longer followed"), View->Pushes, Pushes);

	const TSharedRef<SReceiverSlotBars> Bars = SNew(SReceiverSlotBars);
	FReceiverSlotStatus Status;
	Status.State = EReceiverSlotState::Cooldown;
	Status.FillRate = 0.25f;
	Bars->SetSlot(EReceiverSlot::Grenade, Status);
	const double Pushed = Bars->GetPushTime(EReceiverSlot::Grenade);
	TestEqual(TEXT("View advances the cooldown fill by itself"), Bars->GetDisplayedFraction(EReceiverSlot::Grenade, Pushed + 2.0), 0.5f, 0.001f);
	TestEqual(TEXT("Fill stops at full"), Bars->GetDisplayedFraction(EReceiverSlot::Grenade, Pushed + 10.0), 1.f, 0.001f);
	TestEqual(TEXT("Cooldown colour"), Bars->GetColor(EReceiverSlot::Grenade).GetSpecifiedColor(), HudColors::ForReceiverSlot(EReceiverSlotState::Cooldown));
	TestFalse(TEXT("Hidden slot is collapsed"), Bars->GetRowVisibility(EReceiverSlot::Shield).IsVisible());
	TestTrue(TEXT("Shown slot is visible"), Bars->GetRowVisibility(EReceiverSlot::Grenade).IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudReceiverSlotsClientTest, "TypicalShooter.CombatHud.ReceiverSlotsChangedBeforeBeginPlay", ShootingTest::Flags)
bool FCombatHudReceiverSlotsClientTest::RunTest(const FString& Parameters)
{
	// A client: the HUD follows the pawn before its slot status component has begun play, and a cooldown replicated
	// before that too, so no change event reaches the component. The HUD must still see the cooldown end.
	using namespace PowerGridTest;
	using CombatHudReceiverSlotsTest::FFakeView;
	const ShootingTest::FWorldFixture F(true);
	const FArmed A(F);
	A.Inventory->AddItem(Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	UReceiverCooldownsComponent* Cooldowns = A.Character->FindComponentByClass<UReceiverCooldownsComponent>();
	UReceiverSlotsStatusComponent* Model = NewObject<UReceiverSlotsStatusComponent>(A.Character);

	const TSharedRef<FFakeView> View = MakeShared<FFakeView>();
	const TStrongObjectPtr<UReceiverSlots_Presenter> Presenter(NewObject<UReceiverSlots_Presenter>()); // ticking the world may collect garbage
	Presenter->SetView(View);
	Presenter->SetModel(Model);
	Cooldowns->StartCooldown(EReceiverSlot::Grenade, 1.f);

	Model->RegisterComponent(); // begins play: the actor already has
	TestEqual(TEXT("The HUD sees the running cooldown"), View->Shown.FindRef(EReceiverSlot::Grenade).State, EReceiverSlotState::Cooldown);
	F.Tick(1.2f);
	TestEqual(TEXT("The HUD sees the cooldown end"), View->Shown.FindRef(EReceiverSlot::Grenade).State, EReceiverSlotState::Ready);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudCooldownSkewTest, "TypicalShooter.CombatHud.CooldownRemainingWithinDuration", ShootingTest::Flags)
bool FCombatHudCooldownSkewTest::RunTest(const FString& Parameters)
{
	// A client's estimate of the server time lags at first (no game state yet: local time): a cooldown must not look
	// longer than it is, and one of zero length (the starting reload) not at all.
	FReceiverCooldown Cooldown;
	Cooldown.EndTime = 10.12;
	Cooldown.Duration = 0.f;
	TestEqual(TEXT("A zero length cooldown is over"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 10.0), 0.f);
	Cooldown.EndTime = 12.0;
	Cooldown.Duration = 4.f;
	TestEqual(TEXT("A lagging clock: at most the duration"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 7.0), 4.f);
	TestEqual(TEXT("In time: the time left"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 10.5), 1.5f, 0.001f);
	TestEqual(TEXT("Past the end: 0"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 13.0), 0.f);
	return true;
}

#endif

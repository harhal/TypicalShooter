// Heat bars of the weapons and the shield in MVP (ItemUpgrades R40, R20a): USlotHeatStatusComponent is the model,
// USlotHeat_Presenter pushes the slots into an ISlotHeat_View, SSlotHeatBars draws them and cools them by itself between pushes.

#include "Tests/ShieldItemFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildSettings.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/SlotHeatStatusComponent.h"
#include "UI/CombatHud/SlotHeat_Presenter.h"
#include "UI/Slate/SlotHeatBars.h"
#include "UI/Style/HudStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Weapons/ActiveWeaponComponent.h"

namespace CombatHudSlotHeatTest
{
	using namespace ItemBuildFixture;

	struct FFakeView : ISlotHeat_View
	{
		TArray<FHudSlotHeat> Shown;
		int32 Pushes = 0;
		virtual void SetHeats(const TArray<FHudSlotHeat>& Heats) override
		{
			Shown = Heats;
			++Pushes;
		}
	};

	/** A gun up to 100 and a shield up to 100, both cool 10 per second. */
	struct FHudFixture : FShieldFixture
	{
		UActiveWeaponComponent* Weapons = nullptr;
		USlotHeatStatusComponent* Model = nullptr;

		FHudFixture()
		{
			Weapons = NewObject<UActiveWeaponComponent>(Actor, TEXT("Weapons"));
			Weapons->RegisterComponent();
			FItem Gun(TEXT("Weapon"), {});
			Gun.Own(TEXT("MaxHeat"), 100.f);
			Gun.Own(TEXT("Cooling"), 10.f);
			Put(Gun, 0, 0);
			Model = NewObject<USlotHeatStatusComponent>(Actor, TEXT("Heat Status"));
			Model->RegisterComponent();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudSlotHeatModelTest, "TypicalShooter.CombatHud.SlotHeat.PushedOnChange", ItemBuildFixture::Flags)
bool FCombatHudSlotHeatModelTest::RunTest(const FString& Parameters)
{
	using namespace CombatHudSlotHeatTest;
	const FHudFixture F;
	const TSharedRef<FFakeView> View = MakeShared<FFakeView>();
	const TStrongObjectPtr<USlotHeat_Presenter> Presenter(NewObject<USlotHeat_Presenter>());
	Presenter->SetView(View);
	TestTrue(TEXT("No model, no bars"), View->Shown.IsEmpty());
	Presenter->SetModel(F.Model);
	if (!TestEqual(TEXT("A bar for the weapon in its slot, none for the empty ones"), View->Shown.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("... it is in hand and cold"), View->Shown[0].bActive && View->Shown[0].Fraction == 0.f);

	F.PutShield(MakeShield());
	if (!TestEqual(TEXT("A shield put in gets its bar"), View->Shown.Num(), 2))
	{
		return false;
	}
	TestFalse(TEXT("... after the weapons"), View->Shown[1].bActive);
	F.Hit(40.f);
	TestEqual(TEXT("A stopped hit heats it"), View->Shown[1].Fraction, 0.4f, 0.001f);
	TestTrue(TEXT("... it is not jammed, there is no window"), !View->Shown[1].bJammed && View->Shown[1].WindowFrom == View->Shown[1].WindowTo);

	F.Heat->AddHeat(F.WeaponSlot, 100.f);
	const FSlotOverheat& Rules = GetDefault<UItemBuildSettings>()->Overheat;
	TestTrue(TEXT("The jammed weapon shows the window"), View->Shown[0].bJammed && View->Shown[0].WindowFrom == Rules.From && View->Shown[0].WindowTo == Rules.To);
	TestEqual(TEXT("... and cools by its rate"), View->Shown[0].CoolingRate, 0.1f, 0.001f);
	F.World->TimeSeconds += (1.f - (Rules.From + Rules.To) / 2.f) * 10.f;
	TestTrue(TEXT("Overheated"), F.Heat->PressOverheat(F.WeaponSlot));
	TestTrue(TEXT("... still jammed, the window is gone"), View->Shown[0].bJammed && View->Shown[0].WindowFrom == View->Shown[0].WindowTo);

	Presenter->SetModel(nullptr);
	const int32 Pushes = View->Pushes;
	F.Hit(10.f);
	TestEqual(TEXT("The old model is no longer followed"), View->Pushes, Pushes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudSlotHeatViewTest, "TypicalShooter.CombatHud.SlotHeat.BarsCoolByThemselves", ItemBuildFixture::Flags)
bool FCombatHudSlotHeatViewTest::RunTest(const FString& Parameters)
{
	double Now = 5.0;
	const TSharedRef<SSlotHeatBars> Bars = SNew(SSlotHeatBars).BarSize(FVector2D(100.f, 6.f)).Clock([&Now] { return Now; });
	FHudSlotHeat Jammed;
	Jammed.Fraction = 1.f;
	Jammed.CoolingRate = 0.1f;
	Jammed.bJammed = true;
	Jammed.bActive = true;
	Jammed.WindowFrom = 0.6f;
	Jammed.WindowTo = 0.4f;
	Bars->SetHeats({ Jammed, FHudSlotHeat() });
	TestEqual(TEXT("A row each"), Bars->GetRowCount(), 2);
	TestEqual(TEXT("Jammed"), Bars->GetStatusText(0).ToString(), UCombatHudSettings::Get().JammedText.ToString());
	TestTrue(TEXT("... in another colour"), Bars->GetBarColor(0) != Bars->GetBarColor(1));
	TestTrue(TEXT("The weapon in hand stands out"), Bars->GetNameColor(0) != Bars->GetNameColor(1));
	TestTrue(TEXT("The mark is seen beforehand, only of the jammed one"), Bars->GetMarkVisibility(0).IsVisible() && !Bars->GetMarkVisibility(1).IsVisible());
	const FSlateColor Waiting = Bars->GetMarkColor(0);

	Now += 5.0;
	TestEqual(TEXT("It cools by itself"), Bars->GetFraction(0), 0.5f, 0.001f);
	TestTrue(TEXT("The mark lights up in the window"), Bars->GetMarkColor(0) != Waiting);
	Now += 2.0;
	TestFalse(TEXT("Missed, it is gone"), Bars->GetMarkVisibility(0).IsVisible());
	TestFalse(TEXT("... the slot is still jammed"), Bars->GetStatusText(0).IsEmpty());
	Now += 4.0;
	TestTrue(TEXT("Cold, it is not"), Bars->GetFraction(0) == 0.f && Bars->GetStatusText(0).IsEmpty());
	return true;
}

#endif

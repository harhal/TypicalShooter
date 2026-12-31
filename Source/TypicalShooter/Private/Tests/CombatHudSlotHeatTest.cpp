// Heat bars of the weapons and the shield in MVP (ItemUpgrades R40, R20a): USlotHeatStatusComponent is the model,
// USlotHeat_Presenter pushes the slots into an ISlotHeat_View, SSlotHeatBars draws them and cools them by itself between pushes.

#include "Tests/ShieldItemFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildSettings.h"
#include "Items/ItemTags.h"
#include "Tests/TestItemAbility.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudOtherSlotsTest, "TypicalShooter.CombatHud.SlotHeat.DodgeAndRebirth", ItemBuildFixture::Flags)
bool FCombatHudOtherSlotsTest::RunTest(const FString& Parameters)
{
	using namespace CombatHudSlotHeatTest;
	const FHudFixture F;
	UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
	Layout->Radius = 4;
	Layout->Slots = { { FHhAxialCoord(0, 0), Role(TEXT("Weapon")) }, { FHhAxialCoord(-3, 0), Role(TEXT("Dodge")) }, { FHhAxialCoord(3, 0), Role(TEXT("Rebirth")) } };
	F.Inventory->SetSlots(Layout, { 0, 1, 2 });
	const UCombatHudSettings& Texts = UCombatHudSettings::Get();
	const auto Heating = [](const TCHAR* Of)
	{
		FItem Item(Of, {});
		Item.Own(TEXT("MaxHeat"), 100.f);
		Item.Own(TEXT("Cooling"), 10.f);
		return Item;
	};
	F.Put(Heating(TEXT("Dodge")), -3, 0);
	UInventoryItem* Rebirth = F.Put(Heating(TEXT("Rebirth")), 3, 0);
	TArray<FHudSlotHeat> Shown = F.Model->GetHudSlotHeats();
	if (!TestEqual(TEXT("The weapon, the dodge and the rebirth"), Shown.Num(), 3))
	{
		return false;
	}
	TestTrue(TEXT("The dodge shows its heat only"), Shown[1].bHeats && Shown[1].Status.IsEmpty());
	TestTrue(TEXT("The rebirth says it is ready"), Shown[2].Status.EqualTo(Texts.ReadyText) && !Shown[2].bUnable);
	F.Heat->AddHeat(1, 100.f);
	Shown = F.Model->GetHudSlotHeats();
	TestTrue(TEXT("A jammed dodge has no window: no button cools it"), Shown[1].bJammed && Shown[1].WindowFrom == Shown[1].WindowTo);

	F.Inventory->RemoveItem(Rebirth);
	FItemPort Port;
	Port.Face = EHexFace::Right;
	Port.Resource = ItemTags::Item_Kind_Soul;
	FItem Contract(TEXT("Rebirth"), { Port });
	Contract.Build.Ability = UTestSoulRebirthAbility::StaticClass();
	F.Put(Contract, 3, 0);
	Shown = F.Model->GetHudSlotHeats();
	TestTrue(TEXT("Without a soul the contract is empty, it has no heat"), Shown.Num() == 3 && Shown[2].bUnable && !Shown[2].bHeats && Shown[2].Status.EqualTo(Texts.NoResourceText));
	FTags_ItemFragment Tags;
	Tags.Tags.AddTag(ItemTags::Item_Kind_Soul);
	FInventoryItemManifest Soul;
	Soul.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FTags_ItemFragment>(Tags));
	F.Inventory->AddItem(Soul, FHhAxialCoord(4, 0));
	Shown = F.Model->GetHudSlotHeats();
	TestTrue(TEXT("With one it is ready"), Shown.Num() == 3 && !Shown[2].bUnable && Shown[2].Status.EqualTo(Texts.ReadyText));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudNoPowerTest, "TypicalShooter.CombatHud.SlotHeat.WeaponLacksPower", ItemBuildFixture::Flags)
bool FCombatHudNoPowerTest::RunTest(const FString& Parameters)
{
	using namespace CombatHudSlotHeatTest;
	const FHudFixture F;
	F.Inventory->RemoveItem(F.BaseOf(F.WeaponSlot));
	FItem Hungry(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")) });
	Hungry.Own(TEXT("RequiredPower"), 50.f);
	Hungry.Own(TEXT("Power"), 0.f);
	F.Put(Hungry, 0, 0);
	int32 Told = 0;
	F.Model->GetHudSlotHeatChangedDelegate().AddLambda([&Told] { ++Told; });
	TArray<FHudSlotHeat> Shown = F.Model->GetHudSlotHeats();
	if (!TestEqual(TEXT("It has a row even though it does not heat"), Shown.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("It says it lacks power"), Shown[0].bUnable && Shown[0].Status.EqualTo(UCombatHudSettings::Get().NoPowerText));

	const TSharedRef<SSlotHeatBars> Bars = SNew(SSlotHeatBars).BarSize(FVector2D(100.f, 6.f));
	Bars->SetHeats({ Shown[0], FHudSlotHeat() });
	TestEqual(TEXT("... on the screen"), Bars->GetStatusText(0).ToString(), UCombatHudSettings::Get().NoPowerText.ToString());
	TestTrue(TEXT("... in the colour of danger, without a bar"), Bars->GetBarColor(0) != Bars->GetBarColor(1) && !Bars->GetBarVisibility(0).IsVisible() && Bars->GetBarVisibility(1).IsVisible());

	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 60.f);
	F.Put(Battery, 1, 0);
	TestTrue(TEXT("A battery gives it the power"), Told > 0 && F.Model->GetHudSlotHeats().IsEmpty());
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

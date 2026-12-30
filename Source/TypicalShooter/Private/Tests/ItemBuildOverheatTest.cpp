// The overheat of a jammed slot: a press in the window drops the heat and tells the item (ItemUpgrades R20a).

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildOverheatTest
{
	using namespace ItemBuildFixture;

	/** Up to 100 of heat, cools 10 per second. */
	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), {});
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Own(TEXT("Cooling"), 10.f);
		return Gun;
	}

	const FSlotOverheat& Rules() { return GetDefault<UItemBuildSettings>()->Overheat; }

	/** Heat in the middle of the window, of 100. */
	float Middle() { return (Rules().From + Rules().To) * 50.f; }

	/** Cools from the limit to the middle of the window. */
	void WaitForWindow(const FAbilityFixture& F) { F.World->TimeSeconds += (100.f - Middle()) / 10.f; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOverheatWindowTest, "TypicalShooter.ItemBuild.Overheat.OnlyInTheWindow", ItemBuildFixture::Flags)
bool FItemOverheatWindowTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOverheatTest;
	const FAbilityFixture F(MakeGun());
	const int32 Slot = F.WeaponSlot;
	TestTrue(TEXT("The game has a window and a loss"), Rules().From < 1.f && Rules().To > 0.f && Rules().From > Rules().To && Rules().Loss > 0.f);
	TestFalse(TEXT("Not of a cold slot"), F.Heat->TryOverheat(Slot));
	F.Heat->AddHeat(Slot, Middle());
	TestFalse(TEXT("Not of a hot slot that is not jammed"), F.Heat->TryOverheat(Slot));
	F.Heat->AddHeat(Slot, 100.f);
	TestFalse(TEXT("Too early"), F.Heat->TryOverheat(Slot));
	TestEqual(TEXT("... which costs nothing"), F.Heat->GetHeat(Slot), 100.f);
	WaitForWindow(F);
	TestTrue(TEXT("In the window"), F.Heat->CanOverheat(Slot) && F.Heat->TryOverheat(Slot));
	TestEqual(TEXT("... the heat drops by a share of the limit"), F.Heat->GetHeat(Slot), FMath::Max(Middle() - Rules().Loss * 100.f, 0.f), 0.01f);
	TestTrue(TEXT("... the slot is still jammed"), F.Heat->IsJammed(Slot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOverheatOnceTest, "TypicalShooter.ItemBuild.Overheat.OnceAJam", ItemBuildFixture::Flags)
bool FItemOverheatOnceTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOverheatTest;
	const FAbilityFixture F(MakeGun());
	const int32 Slot = F.WeaponSlot;
	TArray<int32> Told;
	F.Heat->GetOverheatDelegate().AddLambda([&Told](const int32 Each, float) { Told.Add(Each); });
	F.Heat->AddHeat(Slot, 100.f);
	F.World->TimeSeconds += (1.f - Rules().From) * 10.f + 0.01;
	TestTrue(TEXT("At the start of the window"), F.Heat->TryOverheat(Slot));
	TestFalse(TEXT("Not twice, wherever the heat is now"), F.Heat->CanOverheat(Slot) || F.Heat->TryOverheat(Slot));
	TestEqual(TEXT("Told once, of this slot"), Told, TArray<int32>{ Slot });

	F.World->TimeSeconds += 20.f;
	F.Heat->AddHeat(Slot, 100.f);
	F.World->TimeSeconds += 9.9f;
	TestFalse(TEXT("The next jam: too late"), F.Heat->TryOverheat(Slot));
	F.World->TimeSeconds += 1.f;
	F.Heat->AddHeat(Slot, 100.f);
	WaitForWindow(F);
	TestTrue(TEXT("... the one after: in time"), F.Heat->TryOverheat(Slot));
	return true;
}

#endif

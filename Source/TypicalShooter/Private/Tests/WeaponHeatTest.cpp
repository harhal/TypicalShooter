// The heat of the weapon slots (ItemUpgrades R17-R19, R21).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Weapons/WeaponHeatComponent.h"

namespace WeaponHeatTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun(const float MaxHeat, const float Cooling)
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Radiator")) });
		Gun.Own(TEXT("MaxHeat"), MaxHeat);
		Gun.Own(TEXT("Cooling"), Cooling);
		return Gun;
	}

	/** Two weapon slots: the first with a built-in gun (limit 100, cooling 10), the second empty. */
	struct FHeatFixture : FBuildsFixture
	{
		static constexpr int32 First = WeaponSlot;
		static constexpr int32 Second = ShieldSlot;
		UWeaponHeatComponent* Heat = nullptr;

		FHeatFixture() : FBuildsFixture(MakeGun(100.f, 10.f))
		{
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots[Second].Role = Role(TEXT("Weapon"));
			Inventory->SetSlots(Layout, { First, Second });
			Heat = NewObject<UWeaponHeatComponent>(Actor, TEXT("Heat"));
			Heat->RegisterComponent();
		}

		void Wait(const float Seconds) const { World->TimeSeconds += Seconds; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponHeatJamTest, "TypicalShooter.Weapons.Heat.JamsUntilCold", ItemBuildFixture::Flags)
bool FWeaponHeatJamTest::RunTest(const FString& Parameters)
{
	FWeaponHeat Heat;
	Heat.SetCooling(0.0, 10.f);
	Heat.Add(0.0, 60.f, 100.f);
	TestEqual(TEXT("A shot heats"), Heat.GetHeat(0.0), 60.f);
	TestEqual(TEXT("... and the heat falls with time"), Heat.GetHeat(2.0), 40.f);
	TestEqual(TEXT("... down to 0"), Heat.GetHeat(100.0), 0.f);
	TestEqual(TEXT("A clock that lags behind adds nothing"), Heat.GetHeat(-5.0), 60.f);
	TestFalse(TEXT("Below the limit it works"), Heat.IsJammed(0.0));

	Heat.Add(2.0, 70.f, 100.f);
	TestEqual(TEXT("The heat stops at the limit"), Heat.GetHeat(2.0), 100.f);
	TestTrue(TEXT("At the limit it jams"), Heat.IsJammed(2.0));
	TestTrue(TEXT("Below the limit again it is still jammed"), Heat.IsJammed(11.0));
	TestFalse(TEXT("Cold, it works"), Heat.IsJammed(12.0));
	Heat.Add(20.0, 10.f, 100.f);
	TestFalse(TEXT("The next shot does not bring the jam back"), Heat.IsJammed(20.0));

	Heat.SetCooling(20.5, 1.f);
	TestEqual(TEXT("Another cooling rate counts from its moment"), Heat.GetHeat(21.5), 4.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponHeatSlotsTest, "TypicalShooter.Weapons.Heat.EverySlotHasItsOwn", ItemBuildFixture::Flags)
bool FWeaponHeatSlotsTest::RunTest(const FString& Parameters)
{
	using namespace WeaponHeatTest;
	FHeatFixture F;
	TestFalse(TEXT("An empty slot does not heat"), F.Heat->AddHeat(F.Second, 10.f));
	TestFalse(TEXT("... nor one that is not there"), F.Heat->AddHeat(INDEX_NONE, 10.f));
	F.Put(MakeGun(100.f, 20.f), 3, 0);

	TestTrue(TEXT("A weapon heats"), F.Heat->AddHeat(F.First, 100.f));
	TestTrue(TEXT("At its limit it jams"), F.Heat->IsJammed(F.First));
	TestFalse(TEXT("... and takes no more"), F.Heat->AddHeat(F.First, 1.f));
	TestEqual(TEXT("The other slot stays cold"), F.Heat->GetHeat(F.Second), 0.f);
	TestTrue(TEXT("... and works"), F.Heat->AddHeat(F.Second, 80.f));

	F.Wait(2.f);
	TestEqual(TEXT("The first cools at its rate"), F.Heat->GetHeat(F.First), 80.f);
	TestEqual(TEXT("The second at its own, at the same time"), F.Heat->GetHeat(F.Second), 40.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponHeatReplaceTest, "TypicalShooter.Weapons.Heat.StaysWithTheSlot", ItemBuildFixture::Flags)
bool FWeaponHeatReplaceTest::RunTest(const FString& Parameters)
{
	using namespace WeaponHeatTest;
	FHeatFixture F;
	UInventoryItem* Gun = F.Put(MakeGun(100.f, 20.f), 3, 0);
	F.Heat->AddHeat(F.Second, 100.f);
	F.Inventory->RemoveItem(Gun);
	F.Wait(1.f);
	TestEqual(TEXT("Without a weapon the heat stays"), F.Heat->GetHeat(F.Second), 100.f);

	F.Put(MakeGun(200.f, 50.f), 3, 0);
	TestTrue(TEXT("Another weapon finds the slot jammed"), F.Heat->IsJammed(F.Second));
	F.Wait(1.f);
	TestEqual(TEXT("... and cools it at its own rate"), F.Heat->GetHeat(F.Second), 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponHeatUpgradeTest, "TypicalShooter.Weapons.Heat.FollowsUpgrades", ItemBuildFixture::Flags)
bool FWeaponHeatUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace WeaponHeatTest;
	FHeatFixture F;
	int32 NumChanges = 0;
	F.Heat->GetChangedDelegate().AddLambda([&NumChanges] { ++NumChanges; });
	FItem Radiator(TEXT("Radiator"), {});
	Radiator.Give(TEXT("Cooling"), 15.f);
	Radiator.Give(TEXT("MaxHeat"), 100.f);

	F.Heat->AddHeat(F.First, 90.f);
	UInventoryItem* Placed = F.Put(Radiator, 1, 0);
	TestEqual(TEXT("The shot and the new rate are told"), NumChanges, 2);
	F.Put(Radiator, -2, 0);
	TestEqual(TEXT("A change that is not the weapon's is not"), NumChanges, 2);
	F.Wait(2.f);
	TestEqual(TEXT("The radiator cools from the moment it was put"), F.Heat->GetHeat(F.First), 40.f);
	F.Heat->AddHeat(F.First, 110.f);
	TestFalse(TEXT("... and raises the limit"), F.Heat->IsJammed(F.First));

	F.Inventory->RemoveItem(Placed);
	TestEqual(TEXT("Without it the heat is cut to the old limit"), F.Heat->GetHeat(F.First), 100.f);
	TestTrue(TEXT("... and the weapon jams"), F.Heat->IsJammed(F.First));
	return true;
}

#endif

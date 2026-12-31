// The weapon in hand smokes while it is jammed (ItemUpgrades R19).

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponSmokeComponent.h"
#include "Weapons/WeaponSmokeSettings.h"

namespace WeaponsSmokeTest
{
	using namespace ItemBuildFixture;

	/** Jams at 100, cold 10 seconds later. */
	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), {});
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Own(TEXT("Cooling"), 10.f);
		return Gun;
	}

	struct FSmokeFixture : FAbilityFixture
	{
		UActiveWeaponComponent* Weapons = nullptr;
		UWeaponSmokeComponent* Smoke = nullptr;

		FSmokeFixture() : FAbilityFixture(MakeGun())
		{
			UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
			Layout->Radius = 4;
			Layout->Slots = { { FHhAxialCoord(-3, 0), Role(TEXT("Weapon")) }, { FHhAxialCoord(3, 0), Role(TEXT("Weapon")) } };
			Inventory->SetSlots(Layout, { 0, 1 });
			Weapons = NewObject<UActiveWeaponComponent>(Actor, TEXT("Weapons"));
			Weapons->RegisterComponent();
			Smoke = NewObject<UWeaponSmokeComponent>(Actor, TEXT("Smoke"));
			Smoke->RegisterComponent();
			Put(MakeGun(), -3, 0);
			Put(MakeGun(), 3, 0);
		}

		/** Steps the world's time and, as the engine does, a component that ticks. */
		void Wait(const float Seconds) const
		{
			constexpr float Frame = 0.05f;
			for (float Passed = 0.f; Passed < Seconds; Passed += Frame)
			{
				World->TimeSeconds += Frame;
				if (Smoke->IsComponentTickEnabled())
				{
					Smoke->TickComponent(Frame, LEVELTICK_All, nullptr);
				}
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsSmokeTest, "TypicalShooter.Weapons.Smoke.WhileJammed", ItemBuildFixture::Flags)
bool FWeaponsSmokeTest::RunTest(const FString& Parameters)
{
	using namespace WeaponsSmokeTest;
	const FSmokeFixture F;
	const float Lifetime = GetDefault<UWeaponSmokeSettings>()->Lifetime;
	const int32 First = F.Weapons->GetActiveSlot();
	F.Heat->AddHeat(First, 50.f);
	F.Wait(1.f);
	TestTrue(TEXT("Hot is not jammed: no smoke, no ticking"), F.Smoke->GetPuffCount() == 0 && !F.Smoke->IsComponentTickEnabled());

	F.Heat->AddHeat(First, 100.f);
	F.Wait(1.f);
	TestTrue(TEXT("Jammed, it smokes"), F.Smoke->IsSmoking() && F.Smoke->GetPuffCount() > 0);
	TestTrue(TEXT("Another weapon is taken"), F.Weapons->Step(1));
	F.Wait(Lifetime + 1.f);
	TestTrue(TEXT("The other one does not smoke, the old puffs are gone"), F.Smoke->GetPuffCount() == 0 && !F.Smoke->IsComponentTickEnabled());
	F.Weapons->Step(1);
	F.Wait(1.f);
	TestTrue(TEXT("The jammed one smokes on"), F.Smoke->GetPuffCount() > 0);
	F.Wait(10.f + Lifetime);
	TestTrue(TEXT("Cold, it stops by itself"), F.Smoke->GetPuffCount() == 0 && !F.Smoke->IsComponentTickEnabled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsSmokeLookTest, "TypicalShooter.Weapons.Smoke.LookIsSet", ItemBuildFixture::Flags)
bool FWeaponsSmokeLookTest::RunTest(const FString& Parameters)
{
	const UWeaponSmokeSettings& Look = *GetDefault<UWeaponSmokeSettings>();
	TestNotNull(TEXT("Mesh"), Look.Mesh.LoadSynchronous());
	TestNotNull(TEXT("Material"), Look.Material.LoadSynchronous());
	TestTrue(TEXT("Numbers"), Look.Interval > 0.f && Look.Lifetime > Look.Interval && Look.Size > 0.f);
	return true;
}

#endif

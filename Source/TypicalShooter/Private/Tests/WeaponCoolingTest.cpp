// Active cooling of the weapon in hand (ItemUpgrades R20).

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Weapons/ActiveWeaponComponent.h"

namespace WeaponCoolingTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), {});
		Gun.Own(TEXT("HeatPerShot"), 10.f);
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Own(TEXT("Cooling"), 10.f);
		Gun.Own(TEXT("BurstInterval"), 0.1f);
		Gun.Build.Ability = UTestItemAttackAbility::StaticClass();
		return Gun;
	}

	/** A gun in each of two weapon slots, cooling 10 each; the first in hand. Active cooling adds 40. */
	struct FCoolingFixture : FAbilityFixture
	{
		static constexpr int32 First = WeaponSlot;
		static constexpr int32 Second = ShieldSlot;
		UActiveWeaponComponent* Weapons = nullptr;
		FGameplayAbilitySpecHandle Cooling;

		FCoolingFixture() : FAbilityFixture(MakeGun())
		{
			World->SetBegunPlay(true);
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots[Second].Role = Role(TEXT("Weapon"));
			Inventory->SetSlots(Layout, { First, Second });
			Put(MakeGun(), 3, 0);
			Weapons = NewObject<UActiveWeaponComponent>(Actor, TEXT("Weapons"));
			Weapons->RegisterComponent();
			Cooling = Asc->GiveAbility(FGameplayAbilitySpec(UTestWeaponCoolingAbility::StaticClass(), 1, Button));
		}

		~FCoolingFixture() { World->SetBegunPlay(false); }

		static constexpr int32 Button = 7;
		void Hold() const { Asc->AbilityLocalInputPressed(Button); }
		void Release() const { Asc->AbilityLocalInputReleased(Button); }
		bool IsCooling() const { return Asc->FindAbilitySpecFromHandle(Cooling)->IsActive(); }

		void Tick(const float Seconds) const
		{
			constexpr float Step = 1.f / 64.f; // sums up exactly
			for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponCoolingHeldTest, "TypicalShooter.Weapons.Cooling.WhileHeld", ItemBuildFixture::Flags)
bool FWeaponCoolingHeldTest::RunTest(const FString& Parameters)
{
	using namespace WeaponCoolingTest;
	const FCoolingFixture F;
	F.Hold();
	TestFalse(TEXT("A cold weapon is not cooled"), F.IsCooling());
	F.Release();

	F.Heat->AddHeat(F.First, 90.f);
	F.Heat->AddHeat(F.Second, 90.f);
	F.Hold();
	TestTrue(TEXT("Held, the button cools"), F.IsCooling());
	F.Tick(1.f);
	TestEqual(TEXT("The weapon in hand loses its own cooling and the active one"), F.Heat->GetHeat(F.First), 40.f, 0.1f);
	TestEqual(TEXT("The other one only its own"), F.Heat->GetHeat(F.Second), 80.f, 0.1f);
	F.Release();
	TestFalse(TEXT("Released, it ends"), F.IsCooling());
	F.Tick(1.f);
	TestEqual(TEXT("... and the weapon cools by itself"), F.Heat->GetHeat(F.First), 30.f, 0.1f);

	F.Hold();
	F.Tick(0.5f);
	TestTrue(TEXT("Goes on till the heat is gone"), F.IsCooling());
	F.Tick(0.2f);
	TestFalse(TEXT("... then ends by itself"), F.IsCooling());
	TestEqual(TEXT("... with the weapon cold"), F.Heat->GetHeat(F.First), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponCoolingSwitchTest, "TypicalShooter.Weapons.Cooling.EndsWithTheWeapon", ItemBuildFixture::Flags)
bool FWeaponCoolingSwitchTest::RunTest(const FString& Parameters)
{
	using namespace WeaponCoolingTest;
	const FCoolingFixture F;
	F.Heat->AddHeat(F.First, 90.f);
	F.Heat->AddHeat(F.Second, 90.f);
	F.Hold();
	F.Weapons->Step(1);
	TestEqual(TEXT("The other weapon is in hand"), F.Weapons->GetActiveSlot(), F.Second);
	TestFalse(TEXT("Another weapon in hand ends it"), F.IsCooling());
	F.Tick(1.f);
	TestEqual(TEXT("The first cools by itself again"), F.Heat->GetHeat(F.First), 80.f, 0.1f);
	TestEqual(TEXT("... and so does the second"), F.Heat->GetHeat(F.Second), 80.f, 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponCoolingFireTest, "TypicalShooter.Weapons.Cooling.HoldsTheFire", ItemBuildFixture::Flags)
bool FWeaponCoolingFireTest::RunTest(const FString& Parameters)
{
	using namespace WeaponCoolingTest;
	const FCoolingFixture F;
	const FGameplayAbilitySpecHandle Attack = F.Asc->GiveAbility(
		FGameplayAbilitySpec(UTestItemAttackAbility::StaticClass(), 1, INDEX_NONE, F.BaseOf(F.First)));
	F.Asc->FindAbilitySpecFromHandle(Attack)->InputPressed = true;
	F.Heat->AddHeat(F.First, 50.f);
	TestTrue(TEXT("The hot weapon fires"), F.Asc->TryActivateAbility(Attack));
	F.Hold();
	F.Tick(0.2f);
	TestFalse(TEXT("Cooling ends the fire"), F.Asc->FindAbilitySpecFromHandle(Attack)->IsActive());
	TestFalse(TEXT("... and none starts"), F.Asc->TryActivateAbility(Attack));
	F.Release();
	TestTrue(TEXT("After it the weapon fires"), F.Asc->TryActivateAbility(Attack));

	F.Asc->CancelAllAbilities();
	F.Heat->AddHeat(F.First, 100.f);
	F.Hold();
	TestTrue(TEXT("A jammed weapon is cooled too"), F.Heat->IsJammed(F.First) && F.IsCooling());
	return true;
}

#endif

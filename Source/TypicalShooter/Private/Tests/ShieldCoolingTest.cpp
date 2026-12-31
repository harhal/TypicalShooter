// Active cooling of the shield on its own button (ItemUpgrades R20, R23).

#include "Tests/ShieldItemFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildSettings.h"
#include "Weapons/ActiveWeaponComponent.h"

namespace ShieldCoolingTest
{
	using namespace ItemBuildFixture;

	/** A shield cooling 10 and a gun cooling 10; both actively 40 more, each on its button. */
	struct FCoolingFixture : FShieldFixture
	{
		static constexpr int32 WeaponButton = 7;
		static constexpr int32 ShieldButton = 8;
		UInventoryItem* Shield = nullptr;
		UInventoryItem* Gun = nullptr;
		FGameplayAbilitySpecHandle WeaponCooling;
		FGameplayAbilitySpecHandle ShieldCooling;
		FGameplayAbilitySpecHandle Attack;

		FCoolingFixture()
		{
			World->SetBegunPlay(true);
			UActiveWeaponComponent* Weapons = NewObject<UActiveWeaponComponent>(Actor, TEXT("Weapons"));
			Weapons->RegisterComponent();
			FItem GunItem(TEXT("Weapon"), {});
			GunItem.Own(TEXT("HeatPerShot"), 10.f);
			GunItem.Own(TEXT("MaxHeat"), 100.f);
			GunItem.Own(TEXT("Cooling"), 10.f);
			Gun = Put(GunItem, 0, 0);
			Shield = PutShield(MakeShield());
			WeaponCooling = Asc->GiveAbility(FGameplayAbilitySpec(UTestWeaponCoolingAbility::StaticClass(), 1, WeaponButton));
			ShieldCooling = Asc->GiveAbility(FGameplayAbilitySpec(UTestShieldCoolingAbility::StaticClass(), 1, ShieldButton));
			Attack = Asc->GiveAbility(FGameplayAbilitySpec(UTestItemAttackAbility::StaticClass(), 1, INDEX_NONE, Gun));
		}

		~FCoolingFixture() { World->SetBegunPlay(false); }

		/** Like the attack input of a player. */
		void Hold(const int32 Button) const
		{
			USlotCoolingAbility::PressOverheat(*Asc, Button);
			Asc->AbilityLocalInputPressed(Button);
		}
		void Release(const int32 Button) const { Asc->AbilityLocalInputReleased(Button); }
		/** Pressed at the limit and held into the window, let go there: 50 per second. */
		void HoldIntoWindow(const int32 Button) const
		{
			const FSlotOverheat& Rules = GetDefault<UItemBuildSettings>()->Overheat;
			Hold(Button);
			Tick((1.f - (Rules.From + Rules.To) / 2.f) * 2.f);
			Release(Button);
		}

		UTestItemAttackAbility* GetAttack() const { return Cast<UTestItemAttackAbility>(Asc->FindAbilitySpecFromHandle(Attack)->GetPrimaryInstance()); }
		bool IsActive(const FGameplayAbilitySpecHandle& Handle) const { return Asc->FindAbilitySpecFromHandle(Handle)->IsActive(); }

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldCoolingHeldTest, "TypicalShooter.Shield.Cooling.WhileHeld", ItemBuildFixture::Flags)
bool FShieldCoolingHeldTest::RunTest(const FString& Parameters)
{
	using namespace ShieldCoolingTest;
	const FCoolingFixture F;
	F.Hold(F.ShieldButton);
	TestFalse(TEXT("A cold shield is not cooled"), F.IsActive(F.ShieldCooling));
	F.Release(F.ShieldButton);

	F.Hit(100.f);
	F.Heat->AddHeat(F.WeaponSlot, 90.f);
	F.Hold(F.ShieldButton);
	TestTrue(TEXT("A jammed one is"), F.IsActive(F.ShieldCooling));
	F.Tick(1.f);
	TestEqual(TEXT("It loses its own cooling and the active one"), F.Heat->GetHeat(F.ShieldSlot), 50.f, 0.1f);
	TestEqual(TEXT("The weapon only its own"), F.Heat->GetHeat(F.WeaponSlot), 80.f, 0.1f);
	TestFalse(TEXT("No fire while it is cooled, like with the weapon"), F.Asc->TryActivateAbility(F.Attack));
	F.Tick(1.1f);
	TestFalse(TEXT("Cold, it ends by itself"), F.IsActive(F.ShieldCooling));
	TestEqual(TEXT("... and stops hits again"), F.Hit(30.f), 0.f);
	F.Release(F.ShieldButton);
	F.Hold(F.ShieldButton);
	F.Release(F.ShieldButton);
	TestFalse(TEXT("Released, it ends"), F.IsActive(F.ShieldCooling));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldCoolingOneSlotTest, "TypicalShooter.Shield.Cooling.LastButtonWins", ItemBuildFixture::Flags)
bool FShieldCoolingOneSlotTest::RunTest(const FString& Parameters)
{
	using namespace ShieldCoolingTest;
	const FCoolingFixture F;
	F.Hit(90.f);
	F.Heat->AddHeat(F.WeaponSlot, 90.f);
	F.Hold(F.WeaponButton);
	F.Hold(F.ShieldButton);
	TestTrue(TEXT("The shield is cooled now"), F.IsActive(F.ShieldCooling) && F.Heat->GetActivelyCooledSlot() == F.ShieldSlot);
	TestFalse(TEXT("... the weapon no more"), F.IsActive(F.WeaponCooling));
	F.Release(F.WeaponButton);
	TestEqual(TEXT("Its button let go changes nothing"), F.Heat->GetActivelyCooledSlot(), static_cast<int32>(F.ShieldSlot));
	F.Inventory->DestroyItem(F.Shield);
	F.Tick(0.1f);
	TestFalse(TEXT("The shield taken out ends it"), F.IsActive(F.ShieldCooling));
	TestEqual(TEXT("... nothing is cooled"), F.Heat->GetActivelyCooledSlot(), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldCoolingOverheatTest, "TypicalShooter.Shield.Cooling.PressInTheWindowOverheats", ItemBuildFixture::Flags)
bool FShieldCoolingOverheatTest::RunTest(const FString& Parameters)
{
	using namespace ShieldCoolingTest;
	const FCoolingFixture F;
	const float Loss = GetDefault<UItemBuildSettings>()->Overheat.Loss * 100.f;
	F.Heat->AddHeat(F.WeaponSlot, 100.f);
	TArray<FItemTrigger>& Triggers = F.GetAttack()->Triggers;
	TestTrue(TEXT("The jam itself is told, once"), Triggers.Num() == 1 && Triggers[0].Kind == ItemTriggerTags::Item_Trigger_Heat_Jammed);
	Triggers.Reset();
	F.HoldIntoWindow(F.WeaponButton);
	const float WeaponHeat = F.Heat->GetHeat(F.WeaponSlot);
	TestTrue(TEXT("Held since before the window: no overheat"), F.Heat->CanOverheat(F.WeaponSlot) && Triggers.IsEmpty());
	F.Hold(F.WeaponButton);
	TestEqual(TEXT("Pressed in it, the heat of the weapon drops"), F.Heat->GetHeat(F.WeaponSlot), FMath::Max(WeaponHeat - Loss, 0.f), 0.1f);
	if (TestEqual(TEXT("... its item is told"), Triggers.Num(), 1))
	{
		TestEqual(TEXT("... of an overheat"), Triggers[0].Kind, ItemTriggerTags::Item_Trigger_Overheat.GetTag());
		TestEqual(TEXT("... at the owner"), Triggers[0].Location, F.Actor->GetActorLocation());
		TestEqual(TEXT("... with the heat lost"), Triggers[0].Amount, FMath::Min(Loss, WeaponHeat), 0.1f);
	}
	TestTrue(TEXT("... the button cools on"), F.IsActive(F.WeaponCooling));
	F.Release(F.WeaponButton);

	F.Hit(100.f);
	F.HoldIntoWindow(F.ShieldButton);
	const float ShieldHeat = F.Heat->GetHeat(F.ShieldSlot);
	if (TestTrue(TEXT("The shield is in the window"), F.Heat->CanOverheat(F.ShieldSlot)))
	{
		F.Hold(F.ShieldButton);
		TestEqual(TEXT("Its button does the same to it"), F.Heat->GetHeat(F.ShieldSlot), FMath::Max(ShieldHeat - Loss, 0.f), 0.1f);
		TestEqual(TEXT("... the weapon hears nothing"), Triggers.Num(), 1);
	}
	return true;
}

#endif

// Shots through the power grid: the shot pattern comes from the receiver's ability (power grid R14b).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/PowerEffectsComponent.h"
#include "PowerGrid/PowerEffectsFragment.h"
#include "PowerGrid/SourceAmmoComponent.h"
#include "Shooting/AmmoAttributeSet.h"
#include "Shooting/DefaultAttackSetup.h"
#include "Shooting/ShootingTags.h"
#include "Tests/PowerGridTestFixture.h"

namespace PowerGridShotBonusTest
{
	struct FShooter : PowerGridTest::FArmed
	{
		explicit FShooter(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UAmmoAttributeSet>(Character));
			Asc->SetNumericAttributeBase(UAmmoAttributeSet::GetReserveAttribute(ShootingTags::Ammo_Battery), 1.f);
			NewObject<USourceAmmoComponent>(Character)->RegisterComponent();
			NewObject<UPowerEffectsComponent>(Character)->RegisterComponent();
		}

		/** Fires the primary attack once; the damage of the shot's first projectile of Type. */
		float Shoot(const ShootingTest::FWorldFixture& F, const FGameplayTag& Type)
		{
			Projectiles.Reset();
			const FGameplayAbilitySpec* Spec = FindSpec(EAttackInputID::PrimaryAttack);
			const bool bFired = Spec && Asc->TryActivateAbility(Spec->Handle);
			const float Damage = bFired && Projectiles.Num() > 0 && Projectiles[0].IsValid() ? Projectiles[0]->GetRemainingDamage().Get(Type) : -1.f;
			F.Tick(0.2f);
			return Damage;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerGridReceiverPatternTest, "TypicalShooter.PowerGrid.Receivers.AbilityPattern", ShootingTest::Flags)
bool FPowerGridReceiverPatternTest::RunTest(const FString& Parameters)
{
	using namespace PowerGridShotBonusTest;
	const ShootingTest::FWorldFixture F(true);
	FShooter A(F);
	FInventoryItemManifest Shotgun = PowerGridTest::Manifest(EPowerItemType::Receiver);
	Shotgun.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver.Ability = UShotgunAttackAbility::StaticClass();
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Shotgun, ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	F.Tick(1.f / 60.f);

	A.Shoot(F, ShootingTags::Damage_Type_Physical);
	TestEqual(TEXT("The pattern is the receiver ability's own, whatever the slot (R14b)"), A.Projectiles.Num(), 7);
	return true;
}

#endif

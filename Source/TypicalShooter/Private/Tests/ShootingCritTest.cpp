// Crits (receiver abilities R10): every weapon projectile rolls the crit chance on its own; a crit multiplies its damage
// by 1.5 + Crit Damage. Rolled on the server.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/DefaultAttackSetup.h"
#include "Shooting/ShootingTags.h"
#include "Stats/CharacterStats.h"
#include "Tests/PowerGridTestFixture.h"

namespace ShootingCritTest
{
	/** Character with a powered 7-pellet weapon (10 physical per pellet) and the stats set. */
	struct FShotgunner : PowerGridTest::FArmed
	{
		explicit FShotgunner(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Character));
			FInventoryItemManifest Shotgun = PowerGridTest::Manifest(EPowerItemType::Receiver,
				{ { EAttackAttribute::DamagePhysical, 10.f }, { EAttackAttribute::BurstInterval, 0.1f } });
			Shotgun.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver.Ability = UShotgunAttackAbility::StaticClass();
			Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
			Inventory->AddItem(Shotgun, ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
		}

		void SetStat(const ECharacterStat Stat, const float Value) const
		{
			Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(Stat), Value);
		}

		/** Fires once and returns the physical damage of every projectile of the shot. */
		TArray<float> Shoot(const ShootingTest::FWorldFixture& F)
		{
			Projectiles.Reset();
			const FGameplayAbilitySpec* Spec = FindSpec(EAttackInputID::PrimaryAttack);
			if (Spec)
			{
				Asc->TryActivateAbility(Spec->Handle);
			}
			TArray<float> Damages;
			for (const TWeakObjectPtr<AShotProjectile>& Projectile : Projectiles)
			{
				Damages.Add(Projectile.IsValid() ? Projectile->GetRemainingDamage().Get(ShootingTags::Damage_Type_Physical) : -1.f);
			}
			F.Tick(0.2f);
			return Damages;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingCritRollTest, "TypicalShooter.Shooting.Crit.Roll", ShootingTest::Flags)
bool FShootingCritRollTest::RunTest(const FString& Parameters)
{
	using namespace CharacterStats;
	TestEqual(TEXT("A roll under the chance crits"), RollCritMultiplier(25.f, 50.f, 0.2f), 2.f);
	TestEqual(TEXT("A roll at or over the chance does not"), RollCritMultiplier(25.f, 50.f, 0.25f), 1.f);
	TestEqual(TEXT("No chance, no crit"), RollCritMultiplier(0.f, 50.f, 0.f), 1.f);
	TestEqual(TEXT("Base crit multiplier 1.5"), RollCritMultiplier(100.f, 0.f, 0.99f), 1.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingCritProjectilesTest, "TypicalShooter.Shooting.Crit.Projectiles", ShootingTest::Flags)
bool FShootingCritProjectilesTest::RunTest(const FString& Parameters)
{
	using namespace ShootingCritTest;
	const ShootingTest::FWorldFixture F(true);
	FShotgunner A(F);
	F.Tick(1.f / 60.f);

	TestEqual(TEXT("No crit chance: every pellet deals the base"), A.Shoot(F), TArray<float>({ 10.f, 10.f, 10.f, 10.f, 10.f, 10.f, 10.f }));

	A.SetStat(ECharacterStat::CritChance, 100.f);
	A.SetStat(ECharacterStat::CritDamage, 50.f);
	TestEqual(TEXT("Sure crit: x(1.5 + 0.5) on every pellet"), A.Shoot(F), TArray<float>({ 20.f, 20.f, 20.f, 20.f, 20.f, 20.f, 20.f }));

	// Half chance over three shots (21 pellets): all-equal results are a 1 in 2^20 chance if each pellet rolls alone.
	A.SetStat(ECharacterStat::CritChance, 50.f);
	int32 Crits = 0, Plain = 0;
	for (int32 Shot = 0; Shot < 3; ++Shot)
	{
		for (const float Damage : A.Shoot(F))
		{
			Crits += Damage == 20.f;
			Plain += Damage == 10.f;
		}
	}
	TestEqual(TEXT("Every pellet either crits or not"), Crits + Plain, 21);
	TestTrue(FString::Printf(TEXT("Each pellet rolls on its own (%d crits, %d plain)"), Crits, Plain), Crits > 0 && Plain > 0);
	return true;
}

#endif

// The weapon uses the receiver base x character stats (receiver abilities R7, R11): Weapon Damage scales the damage of
// every type, Fire Rate divides the shot and burst intervals; without the stats set (enemies) the base is unchanged.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/ShootingTags.h"
#include "Shooting/WeaponStats.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/PowerGridTestFixture.h"

namespace ShootingWeaponStatsTest
{
	FAttackStats Base()
	{
		FAttackStats Stats;
		Stats.ShotInterval = 0.06f;
		Stats.BurstInterval = 0.12f;
		Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Acid, 4.f);
		return Stats;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingWeaponStatsApplyTest, "TypicalShooter.Shooting.WeaponStats.Apply", ShootingTest::Flags)
bool FShootingWeaponStatsApplyTest::RunTest(const FString& Parameters)
{
	using namespace ShootingWeaponStatsTest;
	const ShootingTest::FWorldFixture F;
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	Asc->InitAbilityActorInfo(Asc->GetOwner(), Asc->GetOwner());

	FAttackStats NoSet = Base();
	WeaponStats::Apply(NoSet, *Asc);
	TestEqual(TEXT("Without stats the damage is the base (R24)"), NoSet.Damage.Get(ShootingTags::Damage_Type_Physical), 10.f);
	TestEqual(TEXT("Without stats the interval is the base"), NoSet.BurstInterval, 0.12f);

	Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Asc->GetOwner()));
	Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::WeaponDamage), 50.f);
	Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::FireRate), 20.f);
	FAttackStats Stats = Base();
	WeaponStats::Apply(Stats, *Asc);
	TestEqual(TEXT("Weapon Damage scales physical damage (R7)"), Stats.Damage.Get(ShootingTags::Damage_Type_Physical), 15.f);
	TestEqual(TEXT("... and every other type"), Stats.Damage.Get(ShootingTags::Damage_Type_Acid), 6.f);
	TestEqual(TEXT("Fire Rate divides the burst interval"), Stats.BurstInterval, 0.1f);
	TestEqual(TEXT("... and the shot interval"), Stats.ShotInterval, 0.05f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingWeaponStatsShotTest, "TypicalShooter.Shooting.WeaponStats.Shot", ShootingTest::Flags)
bool FShootingWeaponStatsShotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	PowerGridTest::FArmed A(F);
	A.Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(A.Character));
	A.Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::WeaponDamage), 30.f);
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Receiver, { { EAttackAttribute::DamagePhysical, 10.f } }),
		ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	F.Tick(1.f / 60.f);

	const FGameplayAbilitySpec* Spec = A.FindSpec(EAttackInputID::PrimaryAttack);
	TestTrue(TEXT("The weapon fires"), Spec && A.Asc->TryActivateAbility(Spec->Handle));
	if (TestEqual(TEXT("One projectile"), A.Projectiles.Num(), 1) && A.Projectiles[0].IsValid())
	{
		TestEqual(TEXT("The projectile carries base x (1 + Weapon Damage) (R11)"),
			A.Projectiles[0]->GetRemainingDamage().Get(ShootingTags::Damage_Type_Physical), 13.f);
	}
	TestEqual(TEXT("The base attribute itself is untouched"), A.BaseOf(EAttackSlot::Primary, EAttackAttribute::DamagePhysical), 10.f);
	return true;
}

#endif

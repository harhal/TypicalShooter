// Tests for EnemyWeakSpots (enemy tactics R24): zone damage = shot damage (crit already rolled in) x zone multiplier,
// and one projectile wounds an enemy once - the strongest zone it touched, else the body.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/WeakSpots/EnemyWeakSpots.h"
#include "Shooting/ShootingTags.h"
#include "Stats/CharacterStats.h"

namespace EnemiesWeakSpotsDamageTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FShotDamage Shot(const float Physical, const float Plasma = 0.f)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Physical);
		if (Plasma > 0.f)
		{
			Damage.Amounts.Add(ShootingTags::Damage_Type_Plasma, Plasma);
		}
		return Damage;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsDefaultsTest, "TypicalShooter.Enemies.WeakSpots.DamageDefaults", EnemiesWeakSpotsDamageTest::Flags)
bool FEnemiesWeakSpotsDefaultsTest::RunTest(const FString& Parameters)
{
	const float Head = EnemyWeakSpots::DefaultMultiplier(EEnemyWeakSpotKind::Head);
	const float Core = EnemyWeakSpots::DefaultMultiplier(EEnemyWeakSpotKind::Core);
	TestTrue(TEXT("A core hurts more than the body"), Core > 1.f);
	TestTrue(TEXT("The head hurts most"), Head > Core);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsScaleTest, "TypicalShooter.Enemies.WeakSpots.DamageZoneTimesCrit", EnemiesWeakSpotsDamageTest::Flags)
bool FEnemiesWeakSpotsScaleTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesWeakSpotsDamageTest;
	// A sure crit is rolled at the shot, then the head doubles the result: 10 x crit x 2.
	const float Crit = CharacterStats::RollCritMultiplier(100.f, 50.f, 0.f);
	TestTrue(TEXT("The roll is a crit"), Crit > 1.f);
	FShotDamage Damage = Shot(10.f, 4.f);
	Damage.Scale(Crit);
	const FShotDamage Head = EnemyWeakSpots::ScaleForZone(Damage, 2.f);
	TestEqual(TEXT("Physical: damage x crit x zone"), Head.Get(ShootingTags::Damage_Type_Physical), 10.f * Crit * 2.f);
	TestEqual(TEXT("Every damage type"), Head.Get(ShootingTags::Damage_Type_Plasma), 4.f * Crit * 2.f);
	TestEqual(TEXT("Body: x1"), EnemyWeakSpots::ScaleForZone(Damage, 1.f).GetTotal(), Damage.GetTotal());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsPickTest, "TypicalShooter.Enemies.WeakSpots.DamageOncePerEnemy", EnemiesWeakSpotsDamageTest::Flags)
bool FEnemiesWeakSpotsPickTest::RunTest(const FString& Parameters)
{
	TArray<FEnemyHitPart> Parts;
	TestFalse(TEXT("Nothing touched"), EnemyWeakSpots::PickHit(Parts).IsSet());

	Parts.Add({INDEX_NONE, 1.f}); // the capsule
	TOptional<FEnemyHitPart> Hit = EnemyWeakSpots::PickHit(Parts);
	TestTrue(TEXT("Only the body"), Hit.IsSet() && Hit->Zone == INDEX_NONE && Hit->Multiplier == 1.f);

	Parts.Add({0, 1.5f}); // core
	Parts.Add({1, 2.f});  // head
	Parts.Add({INDEX_NONE, 1.f});
	Hit = EnemyWeakSpots::PickHit(Parts);
	TestTrue(TEXT("Zone over body, the strongest zone"), Hit.IsSet() && Hit->Zone == 1 && Hit->Multiplier == 2.f);
	return true;
}

#endif

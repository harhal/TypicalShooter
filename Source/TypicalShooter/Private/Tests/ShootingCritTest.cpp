// Crits: every projectile of a shot rolls the crit chance on its own; a crit multiplies its damage by the base crit + Crit Damage.
// Rolled on the server.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/ShootingTags.h"
#include "Stats/CharacterStats.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/ShotVolley.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestShooting.h"

namespace ShootingCritTest
{
	/** The physical damage of every projectile of a shot of 7 pellets, 10 each; a crit adds 50 % to the base one. */
	TArray<float> Shoot(const ShootingTest::FWorldFixture& F, const float CritChance)
	{
		FShotVolley Volley;
		Volley.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Volley.Stats.ProjectileSpeed = 5000.f;
		Volley.Stats.FireEndDistance = 10000.f;
		Volley.Pattern = GetDefault<UTestShotgunAbility>()->Pattern;
		Volley.ProjectileClass = ATestShotProjectile::StaticClass();
		Volley.CritChance = CritChance;
		Volley.CritDamage = 50.f;
		TArray<float> Damages;
		for (const AShotProjectile* Projectile : ShotVolley::Fire(*F.World->SpawnActor<AActor>(), Volley))
		{
			Damages.Add(Projectile->GetRemainingDamage().Get(ShootingTags::Damage_Type_Physical));
		}
		return Damages;
	}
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
	TestEqual(TEXT("No crit chance: every pellet deals the base"), Shoot(F, 0.f), TArray<float>({ 10.f, 10.f, 10.f, 10.f, 10.f, 10.f, 10.f }));

	TestEqual(TEXT("Sure crit: x(1.5 + 0.5) on every pellet"), Shoot(F, 100.f), TArray<float>({ 20.f, 20.f, 20.f, 20.f, 20.f, 20.f, 20.f }));

	// Half chance over three shots (21 pellets): all-equal results are a 1 in 2^20 chance if each pellet rolls alone.
	int32 Crits = 0, Plain = 0;
	for (int32 Shot = 0; Shot < 3; ++Shot)
	{
		for (const float Damage : Shoot(F, 50.f))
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

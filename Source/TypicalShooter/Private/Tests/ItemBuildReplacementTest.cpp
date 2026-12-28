// Whose behaviour replaces the base's own (ItemUpgrades R11, R14).

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/ItemProjectile.h"
#include "Tests/TestShooting.h"

namespace ItemBuildReplacementTest
{
	using namespace ItemBuildFixture;

	/** Ammo ports on the right and on the left. */
	FItem MakeGun()
	{
		return FItem(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")), Port(EHexFace::Left, TEXT("Ammo")) });
	}

	/** Ammo with power 100 that replaces the projectile. */
	FItem MakeAmmo(const TSubclassOf<AShotProjectile> ProjectileClass)
	{
		FItem Ammo(TEXT("Ammo"), {});
		Ammo.Own(TEXT("Power"), 100.f);
		Ammo.GiveProjectile(ProjectileClass);
		return Ammo;
	}

	UClass* ProjectileOf(const TArray<FItemBuildPlacement>& Items)
	{
		const FItemProjectile* Projectile = SolveFrom(Items)[0].FindReplacement<FItemProjectile>();
		return Projectile ? Projectile->ProjectileClass.Get() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildReplacementTest, "TypicalShooter.ItemBuild.Solver.FirstReplacementClockwise", ItemBuildFixture::Flags)
bool FItemBuildReplacementTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildReplacementTest;
	const FItem Gun = MakeGun();
	const FItem Bullet = MakeAmmo(ATestShotProjectile::StaticClass());
	FItem Rocket = MakeAmmo(ATestRocket::StaticClass());

	TestNull(TEXT("Nobody replaces it"), ProjectileOf({ Gun.At(0, 0) }));
	TestTrue(TEXT("The only one"), ProjectileOf({ Gun.At(0, 0), Bullet.At(-1, 0) }) == ATestShotProjectile::StaticClass());
	TestTrue(TEXT("Of two, the one on the right"), ProjectileOf({ Gun.At(0, 0), Bullet.At(-1, 0), Rocket.At(1, 0) }) == ATestRocket::StaticClass());
	TestTrue(TEXT("... whatever the order of the items"), ProjectileOf({ Gun.At(0, 0), Rocket.At(1, 0), Bullet.At(-1, 0) }) == ATestRocket::StaticClass());

	Rocket.Build.Contributions[0].Conditions.Add(AtLeast(TEXT("Power"), 100.f));
	TestTrue(TEXT("A condition that holds does not push it back"), ProjectileOf({ Gun.At(0, 0), Bullet.At(-1, 0), Rocket.At(1, 0) }) == ATestRocket::StaticClass());
	Rocket.Build.Contributions[0].Conditions[0].Minimum = 300.f;
	TestTrue(TEXT("One that does not leaves it to the next"), ProjectileOf({ Gun.At(0, 0), Bullet.At(-1, 0), Rocket.At(1, 0) }) == ATestShotProjectile::StaticClass());

	FItem Special = MakeGun();
	FItemProjectile Own;
	Own.ProjectileClass = AShotProjectile::StaticClass();
	Special.Build.Rules.AddDefaulted_GetRef().Contribution.Replacements.Add(TInstancedStruct<FItemBehavior>::Make<FItemProjectile>(Own));
	TestTrue(TEXT("The base's own rule replaces too"), ProjectileOf({ Special.At(0, 0) }) == AShotProjectile::StaticClass());
	TestTrue(TEXT("... unless an upgrade does"), ProjectileOf({ Special.At(0, 0), Bullet.At(-1, 0) }) == ATestShotProjectile::StaticClass());
	return true;
}

#endif

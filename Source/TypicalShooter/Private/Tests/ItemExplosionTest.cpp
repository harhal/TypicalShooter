// Explosions of a weapon item's shots (ItemUpgrades R4, R11): at a hit, of a grenade at the end of its fuse, replaced by an upgrade.

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Curses/ReceiverCurse.h"
#include "Grenade/GrenadeProjectile.h"
#include "ItemAbilities/ItemCurse.h"
#include "ItemAbilities/ItemExplosion.h"

namespace ItemExplosionTest
{
	using namespace ItemAttackTest;

	/** The gun with 20 explosion damage within 3 m, the same up to the edge. */
	FItem MakeExplosiveGun()
	{
		FItem Gun = MakeGun();
		Gun.Own(TEXT("ExplosionDamage"), 20.f);
		Gun.Own(TEXT("ExplosionRadius"), 300.f);
		return Gun;
	}

	/** Beside the dummy that is shot at, 2 m from the hit. */
	ATestDummy* SpawnNeighbour(const FAttackFixture& F)
	{
		return F.World->SpawnActor<ATestDummy>(FVector(400.f, 200.f, 0.f), FRotator::ZeroRotator);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemExplosionHitTest, "TypicalShooter.Weapons.Explosion.HurtsAroundTheHit", ItemBuildFixture::Flags)
bool FItemExplosionHitTest::RunTest(const FString& Parameters)
{
	using namespace ItemExplosionTest;
	const FAttackFixture F(MakeExplosiveGun());
	const ATestDummy* Neighbour = SpawnNeighbour(F);
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("The target takes the hit and the explosion"), F.Lost(), 30.f);
	TestEqual(TEXT("... its neighbour the explosion"), Neighbour->GetTotalDamageTaken(), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemExplosionReplacedTest, "TypicalShooter.Weapons.Explosion.UpgradeReplacesIt", ItemBuildFixture::Flags)
bool FItemExplosionReplacedTest::RunTest(const FString& Parameters)
{
	using namespace ItemExplosionTest;
	const FAttackFixture F(MakeExplosiveGun());
	const ATestDummy* Neighbour = SpawnNeighbour(F);
	FItemExplosion Fading;
	Fading.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>();
	FItem Upgrade(TEXT("Power"), {});
	Upgrade.GiveBehavior(Fading);
	F.Put(Upgrade, 1, 0);
	F.Pull();
	F.Tick(0.3f);
	const float Taken = Neighbour->GetTotalDamageTaken();
	TestTrue(FString::Printf(TEXT("The explosion of the upgrade fades towards the edge (%.1f)"), Taken), Taken > 0.f && Taken < 15.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemExplosionCurseTest, "TypicalShooter.Weapons.Explosion.CurseOfTheBuild", ItemBuildFixture::Flags)
bool FItemExplosionCurseTest::RunTest(const FString& Parameters)
{
	using namespace ItemExplosionTest;
	const FAttackFixture F(MakeGun());
	FItemCurse Sticky;
	Sticky.Curse = TInstancedStruct<FReceiverCurse>::Make<FStickyCurse>();
	FItem Upgrade(TEXT("Power"), {});
	Upgrade.GiveBehavior(Sticky);
	F.Put(Upgrade, 1, 0);
	F.Pull();
	F.Tick(0.3f);
	const TActorIterator<ATestShotProjectile> Shot(F.World);
	TestTrue(TEXT("The shot sticks to what it hit"), Shot && Shot->GetAttachParentActor() == F.Dummy);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemGrenadeTest, "TypicalShooter.Grenade.Launcher", ItemBuildFixture::Flags)
bool FItemGrenadeTest::RunTest(const FString& Parameters)
{
	using namespace ItemExplosionTest;
	FItem Launcher = MakeExplosiveGun();
	Launcher.Own(TEXT("FuseTime"), 0.5f);
	Launcher.Own(TEXT("ProjectileSpeed"), 1500.f);
	FItemProjectile Grenade;
	Grenade.ProjectileClass = ATestGrenade::StaticClass();
	Launcher.Build.Rules.AddDefaulted_GetRef().Contribution.Replacements.Add(TInstancedStruct<FItemBehavior>::Make<FItemProjectile>(Grenade));
	const FAttackFixture F(Launcher);
	F.Pull();
	F.Tick(0.4f);
	const TActorIterator<ATestGrenade> Found(F.World);
	const TWeakObjectPtr<ATestGrenade> Thrown = Found ? *Found : nullptr;
	TestTrue(TEXT("The grenade touched the target"), Thrown.IsValid() && Thrown->GetVelocity().X < 0.f);
	TestEqual(TEXT("... which does not hurt"), F.Lost(), 0.f);
	F.Tick(0.2f);
	TestFalse(TEXT("The fuse ends"), Thrown.IsValid());
	TestEqual(TEXT("... with the explosion only"), F.Lost(), 20.f);
	return true;
}

#endif

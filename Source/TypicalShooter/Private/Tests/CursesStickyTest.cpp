// Sticky curse: a sticky projectile stops in its first hit (no piercing) and stays in what it hit, moving with it; a sticky
// grenade sticks to the first thing it touches, stops bouncing and explodes there, following a moving target. Ticking bare
// world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Curses/CurseBehavior.h"
#include "Grenade/GrenadeProjectile.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/TargetDummy.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestShooting.h"

namespace CursesStickyTest
{
	TInstancedStruct<FCurseBehavior> Sticky()
	{
		return TInstancedStruct<FCurseBehavior>::Make<FStickyCurse>();
	}

	float Lost(const ATargetDummy* Dummy)
	{
		return Dummy->MaxHealth - Dummy->GetHealth();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesStickyBulletTest, "TypicalShooter.Curses.Sticky.Bullet", ShootingTest::Flags)
bool FCursesStickyBulletTest::RunTest(const FString& Parameters)
{
	using namespace CursesStickyTest;
	const ShootingTest::FWorldFixture F(true);
	ATargetDummy* First = F.World->SpawnActor<ATestDummy>(FVector(300.f, 0.f, 0.f), FRotator::ZeroRotator);
	ATargetDummy* Second = F.World->SpawnActor<ATestDummy>(FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator);

	FProjectileShotParams Params = TestShooting::ShotParams(0.f); // would pierce everything
	Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
	Params.Speed = 6000.f;
	Params.Curse = Sticky();
	const TWeakObjectPtr<AShotProjectile> Projectile =
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform::Identity, Params);
	F.Tick(0.3f);

	TestEqual(TEXT("The first target is hit"), Lost(First), 10.f);
	TestEqual(TEXT("A sticky shot does not pierce"), Lost(Second), 0.f);
	if (TestTrue(TEXT("The shot stays"), Projectile.IsValid()))
	{
		TestTrue(TEXT("... stuck in the first target"), Projectile->GetAttachParentActor() == First);
		const FVector Before = Projectile->GetActorLocation();
		First->SetActorLocation(First->GetActorLocation() + FVector(0.f, 200.f, 0.f));
		TestEqual(TEXT("... and moves with it"), static_cast<float>((Projectile->GetActorLocation() - Before).Y), 200.f, 0.1f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesStickyGrenadeTest, "TypicalShooter.Curses.Sticky.Grenade", ShootingTest::Flags)
bool FCursesStickyGrenadeTest::RunTest(const FString& Parameters)
{
	using namespace CursesStickyTest;
	const ShootingTest::FWorldFixture F(true);
	ATargetDummy* Target = F.World->SpawnActor<ATestDummy>(FVector(300.f, 0.f, 0.f), FRotator::ZeroRotator);

	FProjectileShotParams Params = TestShooting::GrenadeParams(20.f, 200.f, 1.f);
	Params.Speed = 1500.f;
	Params.Curse = Sticky();
	const TWeakObjectPtr<AGrenadeProjectile> Grenade =
		Cast<AGrenadeProjectile>(AShotProjectile::SpawnShot(F.World, ATestGrenade::StaticClass(), FTransform::Identity, Params));
	F.Tick(0.4f);

	if (TestTrue(TEXT("The grenade is waiting for its fuse"), Grenade.IsValid()))
	{
		TestTrue(TEXT("It stuck to the enemy it touched"), Grenade->IsStuck() && Grenade->GetAttachParentActor() == Target);
		TestTrue(TEXT("... and stopped bouncing"), Grenade->GetVelocity().IsNearlyZero());
	}
	// The target walks 1000 cm away: a stuck grenade comes along and still hurts it.
	Target->SetActorLocation(FVector(300.f, 1000.f, 0.f));
	F.Tick(0.8f);
	TestFalse(TEXT("It explodes when the fuse ends"), Grenade.IsValid());
	TestTrue(FString::Printf(TEXT("... where the target is now (lost %.1f)"), Lost(Target)), Lost(Target) > 10.f);
	return true;
}

#endif

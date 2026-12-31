// Grenade (ItemUpgrades R4): a bouncing projectile that explodes when its fuse ends. The radial explosion of any shot: falloff to
// the edge, no damage through walls. Ticking bare world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Grenade/GrenadeProjectile.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/TargetDummy.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestShooting.h"

namespace GrenadeTest
{
	ATargetDummy* SpawnDummy(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		return F.World->SpawnActor<ATestDummy>(Location, FRotator::ZeroRotator);
	}

	float Lost(const ATargetDummy* Dummy)
	{
		return Dummy->MaxHealth - Dummy->GetHealth();
	}

	AActor* SpawnBox(const ShootingTest::FWorldFixture& F, const FVector& Location, const FVector& Extent)
	{
		AActor* Actor = F.World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
		Box->SetBoxExtent(Extent);
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Actor->SetRootComponent(Box);
		Box->RegisterComponent();
		Box->SetWorldLocation(Location);
		return Actor;
	}

	/** A grenade of 30 damage within 400 cm, for a second, thrown from Location with Velocity. */
	AGrenadeProjectile* Throw(const ShootingTest::FWorldFixture& F, const FVector& Location, const FVector& Velocity)
	{
		FProjectileShotParams Params = TestShooting::GrenadeParams(30.f, 400.f, 1.f);
		Params.Speed = Velocity.Size();
		return Cast<AGrenadeProjectile>(AShotProjectile::SpawnShot(F.World, ATestGrenade::StaticClass(), FTransform(Velocity.Rotation(), Location), Params));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeRadialTest, "TypicalShooter.Grenade.Explosion.Radial", ShootingTest::Flags)
bool FGrenadeRadialTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	ATargetDummy* Near = SpawnDummy(F, FVector(100.f, 0.f, 0.f));
	ATargetDummy* Edge = SpawnDummy(F, FVector(0.f, 400.f, 0.f));
	ATargetDummy* Outside = SpawnDummy(F, FVector(0.f, -700.f, 0.f));
	ATargetDummy* Covered = SpawnDummy(F, FVector(-300.f, 0.f, 0.f));
	SpawnBox(F, FVector(-150.f, 0.f, 0.f), FVector(10.f, 300.f, 300.f));

	TestShooting::GrenadeParams(40.f, 500.f, 1.f).Explosion.Explode(*F.World, FVector::ZeroVector);

	TestEqual(TEXT("Near the centre: almost full damage"), Lost(Near), 40.f * (1.f - 0.75f * 0.2f), 0.01f);
	TestEqual(TEXT("Towards the edge the damage falls off to the edge share"), Lost(Edge), 40.f * (1.f - 0.75f * 0.8f), 0.01f);
	TestEqual(TEXT("Outside the radius: nothing"), Lost(Outside), 0.f);
	TestEqual(TEXT("Behind a wall: nothing"), Lost(Covered), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExplosionShooterTest, "TypicalShooter.Shooting.Explosion.ShooterOnlyWithTheTag", ShootingTest::Flags)
bool FExplosionShooterTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	ATargetDummy* Shooter = SpawnDummy(F, FVector(100.f, 0.f, 0.f));
	ATargetDummy* Other = SpawnDummy(F, FVector(-100.f, 0.f, 0.f));
	FShotExplosion Explosion = TestShooting::GrenadeParams(10.f, 500.f, 1.f).Explosion;
	Explosion.Damage.Instigator = Shooter;
	Explosion.Explode(*F.World, FVector::ZeroVector);
	TestEqual(TEXT("The one who shot is spared"), Lost(Shooter), 0.f);
	TestTrue(TEXT("... the others are not"), Lost(Other) > 0.f);
	Explosion.Damage.Tags.AddTag(ShootingTags::Damage_Trait_HurtsShooter);
	Explosion.Explode(*F.World, FVector::ZeroVector);
	const float HurtOnce = Lost(Shooter);
	TestTrue(TEXT("With the tag the shooter is hurt too"), HurtOnce > 0.f);
	Explosion.Explode(*F.World, FVector::ZeroVector, nullptr, Shooter);
	TestEqual(TEXT("What the blast comes from is not"), Lost(Shooter), HurtOnce);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeProjectileTest, "TypicalShooter.Grenade.Projectile", ShootingTest::Flags)
bool FGrenadeProjectileTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	SpawnBox(F, FVector(0.f, 0.f, -10.f), FVector(3000.f, 3000.f, 10.f));
	ATargetDummy* Dummy = SpawnDummy(F, FVector(250.f, 0.f, 90.f));

	const TWeakObjectPtr<AGrenadeProjectile> Grenade = Throw(F, FVector(0.f, 0.f, 100.f), FVector(300.f, 0.f, -400.f));
	if (!TestTrue(TEXT("The grenade is thrown"), Grenade.IsValid()))
	{
		return false;
	}
	bool bFalling = false, bBounced = false;
	for (int32 Frame = 0; Frame < 48 && Grenade.IsValid(); ++Frame) // 0.8 s
	{
		F.Tick(1.f / 60.f);
		const float Vz = Grenade->GetVelocity().Z;
		bFalling |= Vz < -1.f;
		bBounced |= bFalling && Vz > 1.f;
	}
	if (TestTrue(TEXT("The grenade lives until its fuse ends"), Grenade.IsValid()))
	{
		TestTrue(TEXT("It bounces off the floor"), bBounced);
		TestTrue(FString::Printf(TEXT("It stays above the floor (z %.0f)"), Grenade->GetActorLocation().Z), Grenade->GetActorLocation().Z > 0.f);
		TestEqual(TEXT("No damage before the explosion"), Lost(Dummy), 0.f);
	}

	F.Tick(0.4f);
	TestFalse(TEXT("The grenade explodes after its fuse"), Grenade.IsValid());
	TestTrue(FString::Printf(TEXT("The explosion hurts the dummy nearby (%.1f)"), Lost(Dummy)), Lost(Dummy) > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeThrowDirectionTest, "TypicalShooter.Grenade.ThrowDirection", ShootingTest::Flags)
bool FGrenadeThrowDirectionTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	// The throw velocity is a world velocity, whatever way the thrower faces (not turned again by the spawn rotation).
	for (const FVector& Velocity : { FVector(0.f, 600.f, 300.f), FVector(-500.f, -500.f, 200.f), FVector(400.f, 0.f, 0.f) })
	{
		const AGrenadeProjectile* Grenade = Throw(F, FVector(0.f, 0.f, 1000.f), Velocity);
		if (TestNotNull(TEXT("The grenade is thrown"), Grenade))
		{
			TestTrue(FString::Printf(TEXT("Thrown with %s, flies with %s"), *Velocity.ToCompactString(),
				*Grenade->GetVelocity().ToCompactString()), Grenade->GetVelocity().Equals(Velocity, 0.1f));
		}
	}
	return true;
}

#endif

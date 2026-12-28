// Tests of the centaur's bucket as authored (BossCentaur R5, R5a, R6): raised it stops shots from the front and hides the tanks,
// lowered it leaves the body open.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/TestShooting.h"

namespace EnemiesCentaurBucketTest
{
	/** A player's eyes this high over the floor, this far from the boss. */
	constexpr double EyeHeight = 160.0;
	constexpr double EyeDistance = 1000.0;

	float Lost(const AEnemyCentaur& Boss)
	{
		return Boss.GetHealth()->GetMaxHealth() - Boss.GetHealth()->GetHealth();
	}

	/** A shot of 10 from the front at Height over the boss's middle; it may pierce everything. */
	void FireFromFront(const ShootingTest::FWorldFixture& F, const AEnemyCentaur& Boss, const double Height, const bool bPiercing = false)
	{
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Params.Speed = 5000.f;
		Params.DamageLossPerHit = bPiercing ? 0.f : 1.f;
		const FVector From = Boss.GetActorLocation() + Boss.GetActorForwardVector() * EyeDistance + FVector(0.0, 0.0, Height);
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform((-Boss.GetActorForwardVector()).Rotation(), From), Params);
		F.Tick(0.4f);
	}

	/** Seen from Yaw degrees off the boss's front, is any of the tank's middle line or sides in sight? */
	bool SeesTank(const UWorld& World, const AEnemyCentaur& Boss, const UEnemyBodyPartComponent& Tank, const double Yaw)
	{
		const FVector Floor = Boss.GetActorLocation() - FVector(0.0, 0.0, Boss.GetSimpleCollisionHalfHeight());
		const FVector Eyes = Floor + Boss.GetActorRotation().RotateVector(FRotator(0.0, Yaw, 0.0).Vector()) * EyeDistance + FVector(0.0, 0.0, EyeHeight);
		const FVector Extent = Tank.GetUnscaledBoxExtent();
		for (const double Along : {-0.9, 0.0, 0.9})
		{
			for (const double Side : {-0.9, 0.0, 0.9})
			{
				const FVector Point = Tank.GetComponentTransform().TransformPosition(FVector(Along * Extent.X, Side * Extent.Y, 0.0));
				FHitResult Hit;
				if (World.LineTraceSingleByChannel(Hit, Eyes, Point, ECC_Visibility) && Hit.GetComponent() == &Tank)
				{
					return true;
				}
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurBucketShotsTest, "TypicalShooter.Enemies.Centaur.Bucket.StopsShotsOnGuard", ShootingTest::Flags)
bool FEnemiesCentaurBucketShotsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurBucketTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.2f);
	// The upper half of the raised bucket, in front of the chest.
	const double Height = Boss->GetBucket()->GetRelativeLocation().Z + Boss->GetBucket()->GetUnscaledBoxExtent().Z * 0.6;
	TestTrue(TEXT("It starts raised"), Boss->GetBucketPosition() == EEnemyCentaurBucket::Guard);
	FireFromFront(F, *Boss, Height);
	FireFromFront(F, *Boss, Height, true);
	TestEqual(TEXT("Raised: no damage, by a piercing shot neither"), Lost(*Boss), 0.f);
	TestTrue(TEXT("It goes down"), Boss->MoveBucket(EEnemyCentaurBucket::Floor) && Boss->GetBucketPosition() == EEnemyCentaurBucket::Floor);
	TestFalse(TEXT("... once"), Boss->MoveBucket(EEnemyCentaurBucket::Floor));
	FireFromFront(F, *Boss, Height);
	TestEqual(TEXT("Lowered: the body is open"), Lost(*Boss), 10.f);
	Boss->MoveBucket(EEnemyCentaurBucket::Overhead);
	FireFromFront(F, *Boss, Height);
	TestEqual(TEXT("Over the head: open too"), Lost(*Boss), 20.f);
	TestTrue(TEXT("On guard again"), Boss->MoveBucket(EEnemyCentaurBucket::Guard));
	FireFromFront(F, *Boss, Height);
	TestEqual(TEXT("On guard again: closed"), Lost(*Boss), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurBucketHidesTest, "TypicalShooter.Enemies.Centaur.Bucket.HidesTheTanksFromTheFront", ShootingTest::Flags)
bool FEnemiesCentaurBucketHidesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurBucketTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	const auto FindPart = [Boss](const TCHAR* Name) { return Boss ? FindObjectFast<UEnemyBodyPartComponent>(Boss, Name) : nullptr; };
	const UEnemyBodyPartComponent* Left = FindPart(TEXT("TankLeft"));
	const UEnemyBodyPartComponent* Right = FindPart(TEXT("TankRight"));
	if (!TestNotNull(TEXT("The boss"), Boss) || !TestNotNull(TEXT("The left tank"), Left) || !TestNotNull(TEXT("The right tank"), Right))
	{
		return false;
	}
	F.Tick(0.2f);
	const auto SeesAny = [&](const double Yaw) { return SeesTank(*F.World, *Boss, *Left, Yaw) || SeesTank(*F.World, *Boss, *Right, Yaw); };
	for (const double Yaw : {0.0, 10.0, -10.0, 20.0, -20.0})
	{
		TestFalse(FString::Printf(TEXT("%.0f degrees off the front: hidden"), Yaw), SeesAny(Yaw));
	}
	for (const double Yaw : {45.0, -45.0, 90.0, -90.0, 180.0})
	{
		TestTrue(FString::Printf(TEXT("%.0f degrees off the front: in sight"), Yaw), SeesAny(Yaw));
	}
	return true;
}

#endif

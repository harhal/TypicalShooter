// Tests for weak spots under real projectiles (enemy tactics R23, R24): a bare ticking world, an enemy (the shooter) at
// X = 400 and shots along +X at its head height or its body.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/ShootingTestFixture.h"

namespace EnemiesWeakSpotsProjectileTest
{
	struct FScene
	{
		AEnemyCharacter* Enemy = nullptr;
		const UEnemyWeakSpotComponent* Head = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			const FTransform Transform(FRotator(0.f, 180.f, 0.f), FVector(400.f, 0.f, 0.f));
			Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(AEnemyCharacter::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->FinishSpawning(Transform);
			Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying); // no floor: hold still
			for (const UEnemyWeakSpotComponent* Spot : TInlineComponentArray<UEnemyWeakSpotComponent*>(Enemy))
			{
				Head = Spot->Kind == EEnemyWeakSpotKind::Head ? Spot : Head;
			}
		}

		float Lost() const { return Enemy->GetHealth()->GetMaxHealth() - Enemy->GetHealth()->GetHealth(); }

		/** A 10 physical shot along +X from X = 0 at Height; DamageLoss 0 = it pierces everything. */
		void Fire(const ShootingTest::FWorldFixture& F, const float Height, const float DamageLoss = 1.f) const
		{
			FProjectileShotParams Params;
			Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
			Params.Speed = 5000.f;
			Params.DamageLossPerHit = DamageLoss;
			AShotProjectile::SpawnShot(F.World, AShotProjectile::StaticClass(), FTransform(FVector(0.f, 0.f, Height)), Params);
			F.Tick(0.2f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsShooterHeadTest, "TypicalShooter.Enemies.WeakSpots.ProjectileShooterHasHead", ShootingTest::Flags)
bool FEnemiesWeakSpotsShooterHeadTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsProjectileTest::FScene S(F);
	if (!TestNotNull(TEXT("The shooter has a head zone"), S.Head))
	{
		return false;
	}
	TestEqual(TEXT("Head x2 by default"), S.Head->GetMultiplier(), 2.f);
	const float Top = S.Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float HeadZ = S.Head->GetComponentLocation().Z - S.Enemy->GetActorLocation().Z;
	TestTrue(TEXT("The head is at the top of the capsule"), HeadZ > Top * 0.6f && HeadZ + S.Head->GetScaledSphereRadius() <= Top + 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsHeadShotTest, "TypicalShooter.Enemies.WeakSpots.ProjectileHeadShot", ShootingTest::Flags)
bool FEnemiesWeakSpotsHeadShotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsProjectileTest::FScene S(F);
	if (!TestNotNull(TEXT("Head zone"), S.Head))
	{
		return false;
	}
	// The capsule is hit first, but the shot's path crosses the head: the zone counts.
	S.Fire(F, S.Head->GetComponentLocation().Z);
	TestEqual(TEXT("Head shot: damage x2"), S.Lost(), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsBodyShotTest, "TypicalShooter.Enemies.WeakSpots.ProjectileBodyShot", ShootingTest::Flags)
bool FEnemiesWeakSpotsBodyShotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsProjectileTest::FScene S(F);
	S.Fire(F, S.Enemy->GetActorLocation().Z);
	TestEqual(TEXT("Body shot: damage x1"), S.Lost(), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsPierceOnceTest, "TypicalShooter.Enemies.WeakSpots.ProjectileWoundsOnce", ShootingTest::Flags)
bool FEnemiesWeakSpotsPierceOnceTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsProjectileTest::FScene S(F);
	if (!TestNotNull(TEXT("Head zone"), S.Head))
	{
		return false;
	}
	S.Fire(F, S.Head->GetComponentLocation().Z, 0.f);
	TestEqual(TEXT("A piercing head shot wounds once: capsule and head are not both counted"), S.Lost(), 20.f);
	return true;
}

#endif

// Shared scene for weak spot tests (enemy tactics R23-R26): a bare ticking world, an enemy (the shooter) at X = 400
// facing the origin, held in the air, and 10 damage shots along +X from the origin.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestEnemies.h"
#include "Tests/TestShooting.h"

namespace EnemiesWeakSpotsTest
{
	struct FScene
	{
		AEnemyCharacter* Enemy = nullptr;
		const UEnemyWeakSpotComponent* Head = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			const FTransform Transform(FRotator(0.f, 180.f, 0.f), FVector(400.f, 0.f, 0.f));
			Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->FinishSpawning(Transform);
			Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying); // no floor: hold still
			for (const UEnemyWeakSpotComponent* Spot : TInlineComponentArray<UEnemyWeakSpotComponent*>(Enemy))
			{
				Head = Spot->Kind == EEnemyWeakSpotKind::Head ? Spot : Head;
			}
		}

		/** A core zone of Radius added at Height above the actor (types add their own in code). */
		UEnemyWeakSpotComponent* AddCore(const float Height, const float Radius = 12.f) const
		{
			UEnemyWeakSpotComponent* Core = NewObject<UEnemyWeakSpotComponent>(Enemy);
			Core->Kind = EEnemyWeakSpotKind::Core;
			Core->SetSphereRadius(Radius);
			Core->SetupAttachment(Enemy->GetRootComponent());
			Core->SetRelativeLocation(FVector(0.f, 0.f, Height));
			Core->RegisterComponent();
			return Core;
		}

		float Lost() const { return Enemy->GetHealth()->GetMaxHealth() - Enemy->GetHealth()->GetHealth(); }

		/** A 10 physical shot along +X from X = 0 at Height; DamageLoss 0 = it pierces everything. */
		void Fire(const ShootingTest::FWorldFixture& F, const float Height, const float DamageLoss = 1.f, const float Seconds = 0.2f) const
		{
			FProjectileShotParams Params = TestShooting::ShotParams();
			Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
			Params.Speed = 5000.f;
			Params.DamageLossPerHit = DamageLoss;
			AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform(FVector(0.f, 0.f, Height)), Params);
			F.Tick(Seconds);
		}
	};
}

#endif

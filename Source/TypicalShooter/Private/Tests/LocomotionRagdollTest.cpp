// Death ragdoll (Docs/Features/Locomotion.md, R20): at zero health the body mesh turns into a ragdoll pushed along the
// last hit (projectile travel or away from an explosion).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdoll.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace LocomotionRagdollTest
{
	void HitWith(AActor* Target, const float Amount, const FHitResult& Hit)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		IShotDamageReceiver::FindOnActor(Target)->ReceiveShotDamage(Damage, Hit);
	}

	FHitResult ProjectileHit(const FVector& From, const FVector& To)
	{
		FHitResult Hit;
		Hit.TraceStart = From;
		Hit.TraceEnd = To;
		Hit.ImpactPoint = To;
		Hit.ImpactNormal = (From - To).GetSafeNormal();
		return Hit;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionRagdollDirectionTest, "TypicalShooter.Locomotion.Ragdoll.PushDirection", ShootingTest::Flags)
bool FLocomotionRagdollDirectionTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionRagdollTest;
	TestTrue(TEXT("Projectile: along its travel"),
		DeathRagdoll::PushDirection(ProjectileHit(FVector::ZeroVector, FVector(100.f, 0.f, 0.f))).Equals(FVector::ForwardVector));

	FHitResult Explosion(nullptr, nullptr, FVector::ZeroVector, FVector::RightVector); // grenade hits: normal = away from the center
	TestTrue(TEXT("Explosion: away from the center"), DeathRagdoll::PushDirection(Explosion).Equals(FVector::RightVector));
	TestTrue(TEXT("No hit data: no push"), DeathRagdoll::PushDirection(FHitResult()).IsZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionRagdollOnDeathTest, "TypicalShooter.Locomotion.Ragdoll.OnDeath", ShootingTest::Flags)
bool FLocomotionRagdollOnDeathTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionRagdollTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	UDeathRagdollComponent* Ragdoll = Enemy->FindComponentByClass<UDeathRagdollComponent>();
	if (!TestNotNull(TEXT("Enemies have a death ragdoll"), Ragdoll))
	{
		return false;
	}
	Ragdoll->bRagdollOnDeath = true; // enemies die by their clips, the players fall like this

	HitWith(Enemy, 10.f, ProjectileHit(FVector(-100.f, 0.f, 100.f), FVector(0.f, 0.f, 100.f)));
	TestFalse(TEXT("Alive: no ragdoll"), Ragdoll->IsRagdolling());

	HitWith(Enemy, 1000.f, ProjectileHit(FVector(0.f, -100.f, 100.f), FVector(0.f, 0.f, 100.f)));
	TestTrue(TEXT("Dead: ragdoll"), Ragdoll->IsRagdolling());
	TestTrue(TEXT("Pushed along the killing hit"), Ragdoll->GetImpulse().GetSafeNormal().Equals(FVector::RightVector, 0.01f));
	TestTrue(TEXT("Push strength from the settings"), FMath::IsNearlyEqual(Ragdoll->GetImpulse().Size(), Ragdoll->ImpulseSpeed, 0.1f));
	TestEqual(TEXT("Body mesh uses the ragdoll collision"), Enemy->GetMesh()->GetCollisionProfileName(), Ragdoll->RagdollProfile);
	return true;
}

#endif

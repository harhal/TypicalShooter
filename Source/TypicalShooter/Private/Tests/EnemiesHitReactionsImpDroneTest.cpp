// Tests for the layer that rocks the imp drone from hits, ABP_ImpDrone_HitRocking (Docs/Features/EnemyHitReactions.md R6, R7):
// on the ground its body tilts and crouches over its claws, in the air all of it tilts and shifts; the drone itself flies on.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyImpDrone.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesHitReactionsImpDroneTest
{
	const FVector FromFront(-1.0, 0.0, 0.0);

	/** In the air, or with its claws on the ground. */
	struct FRocked : RockedEnemies::TRocked<AEnemyImpDrone>
	{
		explicit FRocked(const EMovementMode Mode) : TRocked(EnemyTypesTestContent::ImpDrone, TEXT("body"), FVector::ZeroVector, 0.f)
		{
			for (AEnemyImpDrone* Drone : {Hit, Still})
			{
				Drone->GetCharacterMovement()->SetMovementMode(Mode);
			}
			F.Tick(1.f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsImpDroneTest, "TypicalShooter.Enemies.HitReactions.ImpDrone", ShootingTest::Flags)
bool FEnemiesHitReactionsImpDroneTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitReactionsImpDroneTest;
	const TCHAR* Claws[] = {TEXT("leg_l1_claw"), TEXT("leg_l4_claw"), TEXT("leg_r2_claw"), TEXT("leg_r4_claw")};
	for (const EMovementMode Mode : {MOVE_Walking, MOVE_Flying})
	{
		const bool bGround = Mode == MOVE_Walking;
		const FRocked Rocked(Mode);
		const FString Where = bGround ? TEXT("On the ground") : TEXT("In the air");
		TestTrue(Where + TEXT(": both in one pose before the hit"), Rocked.Turned(TEXT("body")) < 0.1);
		const FVector Place = Rocked.Hit->GetActorLocation();
		Rocked.Push(FromFront, 5.f);
		Rocked.F.Tick(0.15f);
		const FVector Body = Rocked.Moved(TEXT("body"));
		const double Front = Rocked.Moved(TEXT("rotor_fl")).Z;
		const double Back = Rocked.Moved(TEXT("rotor_bl")).Z;
		TestTrue(FString::Printf(TEXT("... thrown back, its front up (%s, %.1f over %.1f)"), *Body.ToString(), Front, Back),
			Body.X < -1.0 && Front > Back + 1.0);
		TestTrue(TEXT("... and only the ground makes it crouch"), bGround ? Body.Z < -0.5 : FMath::IsNearlyZero(Body.Z, 0.1));
		for (const TCHAR* Claw : Claws)
		{
			const double Moved = Rocked.Moved(Claw).Size();
			TestTrue(FString::Printf(TEXT("... %s %s (%.2f cm)"), Claw, bGround ? TEXT("stays") : TEXT("goes with it"), Moved),
				bGround ? Moved < 0.5 : Moved > 0.5);
		}
		TestTrue(TEXT("... the drone itself is where it was"), Rocked.Hit->GetActorLocation().Equals(Place, 0.01));
		Rocked.F.Tick(6.f);
		TestTrue(TEXT("... and it dies out"), Rocked.Turned(TEXT("body")) < 0.5);
	}

	const FRocked Dead(MOVE_Flying);
	for (AEnemyImpDrone* Drone : {Dead.Hit, Dead.Still})
	{
		Drone->DeathFuseTime = 5.f;
		EnemiesTest::Hit(Drone, 10.f * Drone->GetHealth()->GetMaxHealth());
	}
	Dead.F.Tick(0.1f);
	Dead.Push(FromFront, 50.f);
	Dead.F.Tick(0.15f);
	TestTrue(TEXT("A hit does not rock a dead drone with its fuse lit"), Dead.Hit->IsDead() && Dead.Turned(TEXT("body")) < 0.5);
	return true;
}

#endif

// Tests for the layer that rocks the scavenger from hits, ABP_Scavenger_HitRocking (Docs/Features/ScavengerBody.md): the trunk
// tilts away from the shot over feet that stay where they were, the head is late; never far.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/RockedEnemies.h"

namespace EnemiesHitReactionsScavengerTest
{
	struct FRocked : RockedEnemies::TRocked<AEnemyCharacter>
	{
		FRocked(const FVector& Direction, const float Damage) : TRocked(EnemyTypesTestContent::Scavenger, TEXT("pelvis"), Direction, Damage) {}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsScavengerTest, "TypicalShooter.Enemies.HitReactions.Scavenger", ShootingTest::Flags)
bool FEnemiesHitReactionsScavengerTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitReactionsScavengerTest;
	const FVector FromFront(-1.0, 0.0, 0.0);
	{
		const FRocked Rocked(FromFront, 5.f);
		TestTrue(TEXT("Both in one pose before the hit shows"), Rocked.Turned(TEXT("pelvis")) < 0.1);
		Rocked.F.Tick(0.15f);
		const double Trunk = Rocked.Turned(TEXT("pelvis"));
		const double Front = Rocked.Moved(TEXT("head")).Z;
		const double Back = Rocked.Moved(TEXT("thigh_l")).Z;
		TestTrue(FString::Printf(TEXT("A shot from the front throws its front up (%.1f deg, %.1f over %.1f cm)"), Trunk, Front, Back),
			Trunk > 1.0 && Front > Back + 0.5);
		const double Head = Rocked.Turned(TEXT("head"));
		TestTrue(FString::Printf(TEXT("... the head is late (%.2f of %.2f deg)"), Head, Trunk), Head < 0.8 * Trunk);
		for (const TCHAR* Foot : {TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r")})
		{
			const double Moved = Rocked.Moved(Foot).Size();
			TestTrue(FString::Printf(TEXT("... %s stays (%.2f cm)"), Foot, Moved), Moved < 0.5);
		}
		Rocked.F.Tick(6.f);
		TestTrue(TEXT("... and it dies out"), Rocked.Turned(TEXT("pelvis")) < 0.5);
	}
	const FRocked FromLeft(FVector(0.0, 1.0, 0.0), 5.f);
	FromLeft.F.Tick(0.15f);
	const double Left = FromLeft.Moved(TEXT("upperarm_l")).Z;
	const double Right = FromLeft.Moved(TEXT("upperarm_r")).Z;
	TestTrue(FString::Printf(TEXT("A shot from the left rolls it to the right (%.2f, %.2f cm)"), Left, Right), Left > Right + 0.3);

	const double Weak = FRocked(FromFront, 1.f).Peak(1.f);
	const double Strong = FRocked(FromFront, 3.f).Peak(1.f);
	const FRocked Huge(FromFront, 1000.f);
	const double Most = Huge.Peak(2.f);
	TestTrue(FString::Printf(TEXT("The harder the hit, the further (%.1f, %.1f deg)"), Weak, Strong), Strong > 1.5 * Weak && Weak > 0.0);
	TestTrue(FString::Printf(TEXT("... but never far (%.1f)"), Most), Most > Strong && Most < 8.0);
	return true;
}

#endif

// Tests for the layer that rocks the cyber dog from hits, ABP_RoboHound_HitRocking (Docs/Features/RoboHoundBody.md R8): the trunk
// tilts away from the shot over paws that stay where they were, the head is late; never far.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/RockedEnemies.h"

namespace EnemiesHitReactionsCyberDogTest
{
	struct FRocked : RockedEnemies::TRocked<AEnemyCharacter>
	{
		FRocked(const FVector& Direction, const float Damage) : TRocked(EnemyTypesTestContent::CyberDog, TEXT("pelvis"), Direction, Damage) {}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsCyberDogTest, "TypicalShooter.Enemies.HitReactions.CyberDog", ShootingTest::Flags)
bool FEnemiesHitReactionsCyberDogTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitReactionsCyberDogTest;
	const FVector FromFront(-1.0, 0.0, 0.0);
	{
		const FRocked Rocked(FromFront, 5.f);
		TestTrue(TEXT("Both in one pose before the hit shows"), Rocked.Turned(TEXT("pelvis")) < 0.1);
		Rocked.F.Tick(0.15f);
		const double Trunk = Rocked.Turned(TEXT("pelvis"));
		const double Front = Rocked.Moved(TEXT("neck_01")).Z;
		const double Back = Rocked.Moved(TEXT("tail_01")).Z;
		TestTrue(FString::Printf(TEXT("A shot from the front throws its front up (%.1f deg, %.1f over %.1f cm)"), Trunk, Front, Back),
			Trunk > 1.0 && Front > Back + 0.5);
		const double Head = Rocked.Turned(TEXT("head"));
		TestTrue(FString::Printf(TEXT("... the head is late (%.2f of %.2f deg)"), Head, Trunk), Head < 0.8 * Trunk);
		for (const TCHAR* Paw : {TEXT("paw_f_l"), TEXT("paw_f_r"), TEXT("paw_b_l"), TEXT("paw_b_r")})
		{
			const double Moved = Rocked.Moved(Paw).Size();
			TestTrue(FString::Printf(TEXT("... %s stays (%.2f cm)"), Paw, Moved), Moved < 0.5);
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

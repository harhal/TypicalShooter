// Test for how a staggered enemy looks (Docs/Features/EnemyHitReactions.md R5): thrown off by the last hit, it stays bent away
// from it until the stagger ends, then straightens.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsStaggerTest, "TypicalShooter.Enemies.HitReactions.Stagger", ShootingTest::Flags)
bool FEnemiesHitReactionsStaggerTest::RunTest(const FString& Parameters)
{
	const TTuple<const TCHAR*, const TCHAR*> Types[] = {{EnemyTypesTestContent::Enforcer, TEXT("spine_01")},
		{EnemyTypesTestContent::ImpSecurity, TEXT("spine_01")}, {EnemyTypesTestContent::ImpDrone, TEXT("body")}, {EnemyTypesTestContent::CyberDog, TEXT("pelvis")}};
	for (const auto& [Type, Pivot] : Types)
	{
		const RockedEnemies::TRocked<AEnemyCharacter> Rocked(Type, Pivot, FVector::ZeroVector, 0.f);
		// The other one is staggered too, by damage from nowhere: whatever clip a stagger plays, both play it.
		for (AEnemyCharacter* Enemy : {Rocked.Hit, Rocked.Still})
		{
			Enemy->GetStagger()->Settings.Duration = 6.f;
			EnemiesTest::Hit(Enemy, 0.4f * Enemy->GetHealth()->GetMaxHealth());
		}
		if (!TestTrue(FString(Type) + TEXT(": staggered"), Rocked.Hit->IsStaggered() && Rocked.Still->IsStaggered()))
		{
			continue;
		}
		Rocked.Push(FVector::BackwardVector, 5.f);
		Rocked.F.Tick(5.f);
		const double Bent = Rocked.Turned(Pivot);
		TestTrue(FString::Printf(TEXT("... stays bent long after the hit (%.1f deg)"), Bent), Bent > 3.0);
		const FQuat Turn = RockedEnemies::Bone(*Rocked.Hit, Pivot).GetRotation() * RockedEnemies::Bone(*Rocked.Still, Pivot).GetRotation().Inverse();
		TestTrue(TEXT("... away from the shot"), Turn.RotateVector(FVector::UpVector).X < -0.03);
		Rocked.F.Tick(7.f);
		TestFalse(TEXT("... the stagger is over"), Rocked.Hit->IsStaggered());
		TestTrue(FString::Printf(TEXT("... and it has straightened (%.1f deg)"), Rocked.Turned(Pivot)), Rocked.Turned(Pivot) < 0.5);
	}
	return true;
}

#endif

// Tests for the layer that rocks the shooters from hits, ABP_Humanoid_HitRocking (Docs/Features/EnemyHitReactions.md R1, R4, R7,
// R8): above the pelvis, away from the shot, the head late; never the dead and never the player, who has the same skeleton.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesHitReactionsShooterTest
{
	struct FRocked : RockedEnemies::TRocked<AEnemyCharacter>
	{
		FRocked(const TCHAR* Type, const FVector& Direction, const float Damage) : TRocked(Type, TEXT("spine_01"), Direction, Damage) {}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsShooterTest, "TypicalShooter.Enemies.HitReactions.Shooter", ShootingTest::Flags)
bool FEnemiesHitReactionsShooterTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitReactionsShooterTest;
	const FVector FromFront(-1.0, 0.0, 0.0);
	for (const TCHAR* Type : {EnemyTypesTestContent::Enforcer, EnemyTypesTestContent::ImpSecurity})
	{
		const FRocked Rocked(Type, FromFront, 5.f);
		TestTrue(FString::Printf(TEXT("%s: both in one pose before the hit shows"), Type), Rocked.Turned(TEXT("spine_01")) < 0.1);
		Rocked.F.Tick(0.15f);
		const FVector Head = Rocked.Moved(TEXT("head"));
		TestTrue(FString::Printf(TEXT("... a shot from the front throws the head back (%s)"), *Head.ToString()),
			Head.X < -1.0 && FMath::Abs(Head.Y) < 0.5);
		TestTrue(TEXT("... with the hand that holds the weapon"), Rocked.Moved(TEXT("hand_r")).Size() > 0.5);
		for (const TCHAR* Stays : {TEXT("pelvis"), TEXT("foot_l"), TEXT("foot_r")})
		{
			TestTrue(FString::Printf(TEXT("... %s stays"), Stays), Rocked.Moved(Stays).IsNearlyZero(0.1));
		}
		const double Body = Rocked.Turned(TEXT("spine_01"));
		const double Late = Rocked.Turned(TEXT("head"));
		TestTrue(FString::Printf(TEXT("... the head is late (%.2f of %.2f deg)"), Late, Body), Late < 0.8 * Body);
		Rocked.F.Tick(6.f);
		TestTrue(TEXT("... and it dies out"), Rocked.Turned(TEXT("spine_01")) < 0.5);

		for (AEnemyCharacter* Enemy : {Rocked.Hit, Rocked.Still})
		{
			Enemy->GetDeathRagdoll()->bRagdollOnDeath = false; // the pose stays comparable
			EnemiesTest::Hit(Enemy, 10.f * Enemy->GetHealth()->GetMaxHealth());
		}
		Rocked.F.Tick(0.1f);
		Rocked.Push(FromFront, 50.f);
		Rocked.F.Tick(0.15f);
		TestTrue(TEXT("... a hit does not rock the dead"), Rocked.Hit->IsDead() && Rocked.Turned(TEXT("spine_01")) < 0.5);
	}
	const FRocked FromLeft(EnemyTypesTestContent::Enforcer, FVector(0.0, 1.0, 0.0), 5.f);
	FromLeft.F.Tick(0.15f);
	TestTrue(TEXT("A shot from the left throws it to the right"), FromLeft.Moved(TEXT("head")).Y > 1.0);

	const double Weak = FRocked(EnemyTypesTestContent::Enforcer, FromFront, 2.f).Peak(1.f);
	const double Strong = FRocked(EnemyTypesTestContent::Enforcer, FromFront, 5.f).Peak(1.f);
	const double Huge = FRocked(EnemyTypesTestContent::Enforcer, FromFront, 1000.f).Peak(2.f);
	TestTrue(FString::Printf(TEXT("The harder the hit, the further (%.1f, %.1f deg)"), Weak, Strong), Strong > 1.5 * Weak && Weak > 0.0);
	TestTrue(FString::Printf(TEXT("... but never far (%.1f)"), Huge), Huge > Strong && Huge < 12.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsLayerTest, "TypicalShooter.Enemies.HitReactions.WhoHasTheLayer", ShootingTest::Flags)
bool FEnemiesHitReactionsLayerTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Path : {EnemyTypesTestContent::ShooterPath,
		TEXT("/Game/Enemies/Blueprints/Common/Test/Common/BP_Boss.BP_Boss_C"),
		TEXT("/Game/Enemies/Blueprints/Finale/Boardroom/Common/BP_Boss_Finale.BP_Boss_Finale_C")})
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(LoadClass<AEnemyCharacter>(nullptr, Path), FTransform::Identity);
		Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
		Enemy->FinishSpawning(FTransform::Identity);
		TestNotNull(FString(Path) + TEXT(" rocks from hits"), Enemy->GetMesh()->GetPostProcessInstance());
	}
	const UClass* Player = LoadClass<ACharacter>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
	TestTrue(TEXT("The player does not"), Player && !Player->GetDefaultObject<ACharacter>()->GetMesh()->GetPostProcessAnimBPClassToBeUsed());
	return true;
}

#endif

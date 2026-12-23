// Tests for the wounded retreat (enemy tactics R4, R5): below RetreatHealthFraction an enemy goes to the far edge of its
// role band (reason Wounded) and gets attack tokens as rarely as an enemy out of the target's view.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Coordination/EnemyTokenPool.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Tactics/EnemyThreat.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTacticsThreatTest
{
	constexpr EAutomationTestFlags PureFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FEnemyTokenCandidate Candidate(const int32 Id, const float Distance, const bool bRetreating)
	{
		FEnemyTokenCandidate C;
		C.Id = Id;
		C.bSeesTarget = true;
		C.DistanceToTarget = Distance;
		C.bRetreating = bRetreating;
		return C;
	}

	/** A lone enemy (pressure role with the token, band 500-900) at the origin, the player at 700 cm. */
	struct FScene
	{
		const ShootingTest::FWorldFixture& F;
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		ACharacter* Player = nullptr;

		FScene(const ShootingTest::FWorldFixture& InF, const bool bCanRetreat) : F(InF)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			const FTransform Transform(FRotator::ZeroRotator, FVector(0.f, 0.f, 100.f));
			Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->bCanRetreat = bCanRetreat;
			Enemy->GetStagger()->Settings.bEnabled = false; // only the retreat here
			Enemy->FinishSpawning(Transform);
			Controller = Cast<AEnemyAIController>(Enemy->GetController());
			APlayerController* PlayerController = F.World->SpawnActor<APlayerController>();
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = F.World->SpawnActor<ACharacter>(FVector(700.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			PlayerController->Possess(Player);
		}

		void Run(const float Seconds) const
		{
			for (int32 Frame = 0; Frame < int32(Seconds * 60.f); ++Frame)
			{
				Controller->UpdateTarget();
				Controller->UpdatePosition(TestEnemies::StandSettings());
				F.Tick(1.f / 60.f);
			}
		}

		/** Down to a fifth of its health. */
		void Wound() const
		{
			EnemiesTest::Hit(Enemy, Enemy->GetHealth()->GetMaxHealth() * 0.8f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesThreatWoundedTest, "TypicalShooter.Enemies.Tactics.Threat.Wounded",
	EnemiesTacticsThreatTest::PureFlags)
bool FEnemiesThreatWoundedTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Healthy"), EnemyThreat::IsWounded(80.f, 100.f, 0.3f));
	TestFalse(TEXT("At the threshold"), EnemyThreat::IsWounded(30.f, 100.f, 0.3f));
	TestTrue(TEXT("Below"), EnemyThreat::IsWounded(29.f, 100.f, 0.3f));
	TestFalse(TEXT("Dead is not retreating"), EnemyThreat::IsWounded(0.f, 100.f, 0.3f));
	TestFalse(TEXT("No max health"), EnemyThreat::IsWounded(0.f, 0.f, 0.3f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesThreatRetreatBandTest, "TypicalShooter.Enemies.Tactics.Threat.RetreatBand",
	EnemiesTacticsThreatTest::PureFlags)
bool FEnemiesThreatRetreatBandTest::RunTest(const FString& Parameters)
{
	const FEnemyDistanceBand Band = EnemyThreat::RetreatBand({500.f, 900.f}, 0.25f);
	TestEqual(TEXT("Far quarter: min"), Band.Min, 800.f);
	TestEqual(TEXT("Far quarter: max"), Band.Max, 900.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesThreatTokensTest, "TypicalShooter.Enemies.Tactics.Threat.RetreatingTokensRarely",
	EnemiesTacticsThreatTest::PureFlags)
bool FEnemiesThreatTokensTest::RunTest(const FString& Parameters)
{
	FEnemyTokenRotationSettings Rotation;
	Rotation.TokenHoldTime = 3.f;
	Rotation.OutOfViewHoldScale = 0.5f;
	// The retreating one is nearer and gets the token first, but holds only half the time.
	const TArray<FEnemyTokenCandidate> Group = {EnemiesTacticsThreatTest::Candidate(1, 100.f, true),
		EnemiesTacticsThreatTest::Candidate(2, 500.f, false)};
	FEnemyTokenPool Pool;
	Pool.Update(0.f, Group, 1, Rotation);
	TestTrue(TEXT("t=0: the nearer one"), Pool.HasToken(1));
	Pool.Update(1.6f, Group, 1, Rotation);
	TestTrue(TEXT("t=1.6: retreating, it held only half the hold time"), Pool.HasToken(2) && !Pool.HasToken(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesThreatRetreatsTest, "TypicalShooter.Enemies.Tactics.Threat.Retreats", ShootingTest::Flags)
bool FEnemiesThreatRetreatsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTacticsThreatTest::FScene S(F, true);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(1.f);
	TestFalse(TEXT("Healthy: not retreating"), S.Enemy->IsRetreating());

	S.Wound();
	S.Run(0.1f);
	TestTrue(TEXT("Wounded: retreating"), S.Enemy->IsRetreating());
	TestEqual(TEXT("Reason: wounded"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::Wounded);
	TestEqual(TEXT("State: retreating"), S.Controller->GetTacticalState(), EEnemyTacticalState::Retreating);
	const double PointDistance = FVector::Dist2D(S.Controller->GetStandPoint(), S.Player->GetActorLocation());
	TestTrue(FString::Printf(TEXT("Stand point on the far edge of the band (%.0f)"), PointDistance), PointDistance >= 790.0 && PointDistance <= 910.0);

	S.Run(3.f);
	const double Distance = FVector::Dist2D(S.Enemy->GetActorLocation(), S.Player->GetActorLocation());
	TestTrue(FString::Printf(TEXT("Backed off (%.0f)"), Distance), Distance >= 750.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesThreatNoRetreatTest, "TypicalShooter.Enemies.Tactics.Threat.NoRetreatForClass", ShootingTest::Flags)
bool FEnemiesThreatNoRetreatTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTacticsThreatTest::FScene S(F, false);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(1.f);
	const FVector Point = S.Controller->GetStandPoint();
	S.Wound();
	S.Run(0.5f);
	TestFalse(TEXT("bCanRetreat off: never retreating"), S.Enemy->IsRetreating());
	TestTrue(TEXT("Keeps its point"), S.Controller->GetStandPoint().Equals(Point, 1.f));
	return true;
}

#endif

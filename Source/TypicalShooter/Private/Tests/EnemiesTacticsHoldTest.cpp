// Tests for the controller side of R1 / R2: the enemy walks to its stand point without re-picking it, holds it until a
// named reason comes (and at least MinHoldTime for the soft ones), and names its state and reason for debugging.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Tactics/EnemyTacticalState.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTacticsHoldTest
{
	struct FScene
	{
		const ShootingTest::FWorldFixture& F;
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		ACharacter* Player = nullptr;

		/** Enemy at the origin (a lone enemy: pressure role with the token, band 500-900), player at PlayerLocation. */
		FScene(const ShootingTest::FWorldFixture& InF, const FVector& PlayerLocation) : F(InF)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			Enemy = EnemiesTest::SpawnEnemy(F);
			Controller = Cast<AEnemyAIController>(Enemy->GetController());
			APlayerController* PlayerController = F.World->SpawnActor<APlayerController>();
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = F.World->SpawnActor<ACharacter>(PlayerLocation + FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			PlayerController->Possess(Player);
			F.Tick(0.2f);
		}

		/** One AI step + one frame. */
		void Step() const
		{
			Controller->UpdateTarget();
			Controller->UpdatePosition(TestEnemies::StandSettings());
			F.Tick(1.f / 60.f);
		}

		/** Steps until the enemy holds its point; false after MaxSeconds. Counts stand point changes on the way. */
		bool WalkToPoint(const float MaxSeconds, int32& OutPointChanges) const
		{
			OutPointChanges = 0;
			FVector Point = Controller->GetStandPoint();
			for (int32 Frame = 0; Frame < int32(MaxSeconds * 60.f); ++Frame)
			{
				Step();
				OutPointChanges += Controller->GetStandPoint().Equals(Point, 1.f) ? 0 : 1;
				Point = Controller->GetStandPoint();
				if (Controller->GetTacticalState() == EEnemyTacticalState::Holding)
				{
					return true;
				}
			}
			return false;
		}

		void MovePlayerBy(const FVector& Offset) const
		{
			Player->SetActorLocation(Player->GetActorLocation() + Offset);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTacticsHoldsPointTest, "TypicalShooter.Enemies.Tactics.HoldsPoint", ShootingTest::Flags)
bool FEnemiesTacticsHoldsPointTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTacticsHoldTest::FScene S(F, FVector(2500.f, 0.f, 0.f));
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Step();
	TestEqual(TEXT("First point: no stand point before"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::NoStandPoint);
	TestEqual(TEXT("Walks to it"), S.Controller->GetTacticalState(), EEnemyTacticalState::Moving);

	int32 Changes = 0;
	if (!TestTrue(TEXT("Reaches its stand point"), S.WalkToPoint(10.f, Changes)))
	{
		return false;
	}
	TestEqual(TEXT("The point is not re-picked on the way (target stands still)"), Changes, 0);

	// A small step of the target is no reason.
	const FVector Point = S.Controller->GetStandPoint();
	S.MovePlayerBy(FVector(100.f, 0.f, 0.f));
	for (int32 Frame = 0; Frame < 60 * 4; ++Frame)
	{
		S.Step();
	}
	TestTrue(TEXT("Target stepped a little: the point is held"), S.Controller->GetStandPoint().Equals(Point, 1.f));
	TestEqual(TEXT("Holding"), S.Controller->GetTacticalState(), EEnemyTacticalState::Holding);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTacticsInterruptTest, "TypicalShooter.Enemies.Tactics.WalksOnAfterInterrupt", ShootingTest::Flags)
bool FEnemiesTacticsInterruptTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTacticsHoldTest::FScene S(F, FVector(2500.f, 0.f, 0.f));
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	// A role change right after the first step swaps the StateTree states and stops the walk (seen on Lvl_FirstPerson:
	// the flanker of every wave stayed where it was born, far out of its band).
	S.Step();
	const FVector Point = S.Controller->GetStandPoint();
	S.Controller->InterruptMove();
	S.Step();
	TestEqual(TEXT("Still on its way"), S.Controller->GetTacticalState(), EEnemyTacticalState::Moving);

	int32 Changes = 0;
	TestTrue(TEXT("Reaches a stand point"), S.WalkToPoint(10.f, Changes));
	TestTrue(TEXT("The same one"), S.Controller->GetStandPoint().Equals(Point, 1.f));
	const double Off = FVector::Dist2D(S.Enemy->GetActorLocation(), Point);
	TestTrue(FString::Printf(TEXT("Stands at it (%.0f cm off)"), Off), Off < 200.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTacticsHoldTimeTest, "TypicalShooter.Enemies.Tactics.HoldsMinTime", ShootingTest::Flags)
bool FEnemiesTacticsHoldTimeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTacticsHoldTest::FScene S(F, FVector(1500.f, 0.f, 0.f));
	int32 Changes = 0;
	if (!TestNotNull(TEXT("AI controller"), S.Controller) || !TestTrue(TEXT("Reaches its stand point"), S.WalkToPoint(10.f, Changes)))
	{
		return false;
	}
	// Right after arriving the target walks far away: the point is out of the band, but the enemy holds it a while.
	const FVector Point = S.Controller->GetStandPoint();
	const float HoldTime = GetDefault<UEnemyCoordinationSettings>()->Reposition.MinHoldTime;
	S.MovePlayerBy(FVector(1500.f, 0.f, 0.f));
	for (int32 Frame = 0; Frame < int32((HoldTime - 0.5f) * 60.f); ++Frame)
	{
		S.Step();
	}
	TestTrue(TEXT("Within the hold time: the point is held"), S.Controller->GetStandPoint().Equals(Point, 1.f));

	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		S.Step();
	}
	TestFalse(TEXT("Hold time over: a new point"), S.Controller->GetStandPoint().Equals(Point, 1.f));
	TestEqual(TEXT("Reason: out of band"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::OutOfBand);
	TestEqual(TEXT("Walks again"), S.Controller->GetTacticalState(), EEnemyTacticalState::Moving);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTacticsDebugTextTest, "TypicalShooter.Enemies.Tactics.DebugText", ShootingTest::Flags)
bool FEnemiesTacticsDebugTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Moving, no reason"), EnemyTacticalState::Describe(EEnemyTacticalState::Moving, EEnemyRepositionReason::None),
		FString(TEXT("Moving")));
	TestEqual(TEXT("Holding after a reason"), EnemyTacticalState::Describe(EEnemyTacticalState::Holding, EEnemyRepositionReason::OutOfBand),
		FString(TEXT("Holding/OutOfBand")));
	TestEqual(TEXT("Idle"), EnemyTacticalState::Describe(EEnemyTacticalState::Idle, EEnemyRepositionReason::None), FString(TEXT("Idle")));
	TestEqual(TEXT("Staggered"), EnemyTacticalState::Describe(EEnemyTacticalState::Staggered, EEnemyRepositionReason::None),
		FString(TEXT("Staggered")));
	return true;
}

#endif

// A push goes on when the enemy stops in the middle of it (push and stun R2): an ability used standing, with and without a path being
// walked, stops only the enemy's own movement; held in place (no movement mode), nothing of the push is left. Ticking bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/EnemyAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/Push.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemyAbility.h"

namespace PushSurvivesStandingTest
{
	struct FPushed
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCharacter* Enemy = nullptr;
		FVector Start = FVector::ZeroVector;

		FPushed()
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			const FTransform Transform(FVector(0.0, 0.0, 100.0));
			Enemy = F.World->SpawnActorDeferred<ATestEnemy>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->AttackAbility = nullptr;
			Enemy->GetAbilities()->Abilities = {UTestEnemyAbility::StaticClass()};
			Enemy->FinishSpawning(Transform);
			Enemy->GetPushable()->Settings.PushLimit = 400.f;
			Run(0.5f);
		}

		void Run(const float Seconds) const
		{
			for (int32 Frame = 0; Frame < FMath::RoundToInt32(Seconds * 60.f); ++Frame)
			{
				F.Tick(1.f / 60.f);
			}
		}

		void WalkAhead() const
		{
			CastChecked<AEnemyAIController>(Enemy->GetController())->MoveToLocation(Enemy->GetActorLocation() + FVector(3000.0, 0.0, 0.0), 100.f, true, false, false, true);
		}

		/** Aside. */
		void Push(const float Lift = 0.f)
		{
			Start = Enemy->GetActorLocation();
			FPush Push;
			Push.Direction = FVector::RightVector;
			Push.Strength = 400.f;
			Push.Lift = Lift;
			Enemy->GetPushable()->Take(Push);
		}

		bool UseAbility() const { return Enemy->GetAbilities()->Use(TestEnemyTags::Ability, Enemy->GetWorld()->SpawnActor<ACharacter>(FVector(800.0, 0.0, 100.0), FRotator::ZeroRotator)); }
		FVector Moved() const { return Enemy->GetActorLocation() - Start; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushSurvivesStandingTest, "TypicalShooter.Push.SurvivesStanding", ShootingTest::Flags)
bool FPushSurvivesStandingTest::RunTest(const FString& Parameters)
{
	using namespace PushSurvivesStandingTest;
	const float Duration = GetDefault<UPushSettings>()->Rules.PushDuration;
	const float Before = Duration / 4.f;
	FPushed Plain;
	Plain.Push();
	Plain.Run(Duration + 0.3f);
	TestTrue(TEXT("Pushed without an ability"), Plain.Moved().Y > 30.0);

	for (const bool bWalks : {false, true})
	{
		const TCHAR* How = bWalks ? TEXT("walking a path") : TEXT("standing");
		FPushed Using;
		if (bWalks)
		{
			Using.WalkAhead();
			Using.Run(0.5f);
			TestTrue(TEXT("It walks"), Using.Enemy->GetVelocity().X > 50.0);
		}
		Using.Push();
		Using.Run(Before);
		const double WalkedOn = Using.Moved().X;
		TestTrue(FString::Printf(TEXT("An ability starts, %s"), How), Using.UseAbility());
		Using.Run(Duration - Before + 0.3f);
		TestEqual(FString::Printf(TEXT("Pushed as far as without it, %s"), How), Using.Moved().Y, Plain.Moved().Y, 2.0);
		TestEqual(FString::Printf(TEXT("Its own walk ends at once, %s"), How), Using.Moved().X, WalkedOn, 5.0);
		TestTrue(FString::Printf(TEXT("Stands afterwards, %s"), How), Using.Enemy->GetVelocity().Size() < 1.0);
	}

	FPushed Lifted;
	Lifted.Push(300.f);
	Lifted.Run(Before);
	const double Rising = Lifted.Enemy->GetVelocity().Z;
	TestTrue(TEXT("Thrown up"), Rising > 50.0);
	Lifted.UseAbility();
	TestEqual(TEXT("It rises on"), Lifted.Enemy->GetVelocity().Z, Rising, 1.0);

	FPushed Held;
	Held.Push();
	Held.Run(Before);
	UCharacterMovementComponent* Movement = Held.Enemy->GetCharacterMovement();
	Movement->StopMovementImmediately();
	Movement->SetMovementMode(MOVE_None);
	Held.Run(0.1f);
	const FVector Place = Held.Enemy->GetActorLocation();
	Movement->SetMovementMode(MOVE_Falling);
	Held.Run(Duration);
	TestTrue(TEXT("Held in place and let go: nothing of the push is left"), FVector::Dist2D(Held.Enemy->GetActorLocation(), Place) < 1.0);
	return true;
}

#endif

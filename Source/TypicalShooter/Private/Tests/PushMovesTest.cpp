// A push moves an enemy by what its type accepts (push and stun R1, R2), on top of its own movement, and leaves the dead and
// the invulnerable alone (R5). Ticking bare world with a floor.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyInvulnerableEffect.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "Push/Push.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace PushMovesTest
{
	constexpr float Limit = 400.f;

	struct FPushedEnemy
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCharacter* Enemy = nullptr;
		FVector Start = FVector::ZeroVector;
		float TopSpeed = 0.f;

		FPushedEnemy()
		{
			EnemiesTest::SpawnFloor(F);
			Enemy = EnemiesTest::SpawnEnemy(F);
			Enemy->GetPushable()->Settings.PushLimit = Limit;
			F.Tick(0.5f);
			Start = Enemy->GetActorLocation();
		}

		void Push(const float Strength, const float Lift = 0.f) const
		{
			FPush Push;
			Push.Direction = FVector::RightVector;
			Push.Strength = Strength;
			Push.Lift = Lift;
			Enemy->GetPushable()->Take(Push);
		}

		/** One frame after another, with the enemy's own movement before each. */
		void Run(const float Seconds, const TFunctionRef<void()> Move = [] {})
		{
			for (int32 Frame = 0; Frame < FMath::RoundToInt32(Seconds * 60.f); ++Frame)
			{
				Move();
				F.Tick(1.f / 60.f);
				TopSpeed = FMath::Max(TopSpeed, static_cast<float>(Enemy->GetVelocity().Y));
			}
		}

		FVector Moved() const { return Enemy->GetActorLocation() - Start; }
	};

	/** A fading push covers half of the way its first speed would. */
	float WayOf(const float Speed)
	{
		return Speed * GetDefault<UPushSettings>()->Rules.PushDuration / 2.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushMovesUpToTheLimitTest, "TypicalShooter.Push.MovesUpToTheLimit", ShootingTest::Flags)
bool FPushMovesUpToTheLimitTest::RunTest(const FString& Parameters)
{
	using namespace PushMovesTest;
	const float Duration = GetDefault<UPushSettings>()->Rules.PushDuration;
	if (!TestTrue(TEXT("The project says how long a push lasts"), Duration > 0.f))
	{
		return false;
	}
	FPushedEnemy Weak;
	Weak.Push(200.f);
	Weak.Run(Duration + 0.3f);
	TestEqual(TEXT("A weak push moves it all its way"), Weak.Moved().Y, double(WayOf(200.f)), 5.0);
	TestTrue(TEXT("... on the floor"), FMath::Abs(Weak.Moved().Z) < 1.0);
	TestTrue(TEXT("... and it stands again"), Weak.Enemy->GetVelocity().Size() < 1.0);

	FPushedEnemy Strong;
	Strong.Push(900.f);
	Strong.Push(900.f);
	Strong.Run(Duration + 0.3f);
	TestEqual(TEXT("Two strong pushes move it only as far as the limit does"), Strong.Moved().Y, double(WayOf(Limit)), 5.0);
	TestTrue(FString::Printf(TEXT("... never faster than the limit (%.0f)"), Strong.TopSpeed), Strong.TopSpeed <= Limit);

	FPushedEnemy Lifted;
	Lifted.Push(800.f, 500.f);
	Lifted.Run(1.f / 60.f);
	TestTrue(FString::Printf(TEXT("The lift shrinks in the same share (%.0f)"), Lifted.Enemy->GetVelocity().Z),
		FMath::IsNearlyEqual(Lifted.Enemy->GetVelocity().Z, 250.0, 20.0));

	FPushedEnemy Boss;
	Boss.Enemy->GetPushable()->Settings.PushResistance = 1.f;
	Boss.Push(5000.f, 1000.f);
	Boss.Run(Duration);
	TestTrue(TEXT("Full resistance: it stands"), Boss.Moved().Size() < 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushAddsToOwnMovementTest, "TypicalShooter.Push.AddsToOwnMovement", ShootingTest::Flags)
bool FPushAddsToOwnMovementTest::RunTest(const FString& Parameters)
{
	using namespace PushMovesTest;
	const float Duration = GetDefault<UPushSettings>()->Rules.PushDuration;
	FPushedEnemy Walking;
	const auto Walk = [&Walking] { Walking.Enemy->AddMovementInput(FVector::ForwardVector); };
	Walking.Run(0.5f, Walk);
	Walking.Start = Walking.Enemy->GetActorLocation();
	const double WalkSpeed = Walking.Enemy->GetVelocity().X;
	Walking.Push(300.f);
	Walking.Run(Duration, Walk);
	TestEqual(TEXT("It walks on while pushed"), Walking.Moved().X, WalkSpeed * Duration, 10.0);
	TestEqual(TEXT("... and is moved aside"), Walking.Moved().Y, double(WayOf(300.f)), 10.0);

	// A dash or a flight sets its own velocity every frame.
	FPushedEnemy Flying;
	UTSCharacterMovementComponent* Movement = CastChecked<UTSCharacterMovementComponent>(Flying.Enemy->GetCharacterMovement());
	Movement->SetMovementMode(MOVE_Flying);
	Movement->MaxFlySpeed = 1000.f;
	const auto Fly = [Movement] { Movement->SetOwnVelocity(FVector(500.0, 0.0, 0.0)); };
	Flying.Push(300.f);
	Flying.Run(Duration, Fly);
	TestEqual(TEXT("It flies on while pushed"), Flying.Moved().X, 500.0 * Duration, 15.0);
	TestEqual(TEXT("... and is moved aside"), Flying.Moved().Y, double(WayOf(300.f)), 10.0);
	TestTrue(TEXT("Its own velocity does not count the push"), FMath::Abs(Movement->GetOwnVelocity().Y) < 20.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushLeavesDeadAndInvulnerableTest, "TypicalShooter.Push.LeavesDeadAndInvulnerable", ShootingTest::Flags)
bool FPushLeavesDeadAndInvulnerableTest::RunTest(const FString& Parameters)
{
	using namespace PushMovesTest;
	FPushedEnemy Linked;
	UAbilitySystemComponent* Asc = Linked.Enemy->GetAbilitySystemComponent();
	const FActiveGameplayEffectHandle Link = Asc->ApplyGameplayEffectToSelf(
		GetDefault<UEnemyInvulnerableEffect>(), 1.f, Asc->MakeEffectContext());
	Linked.Push(300.f, 200.f);
	Linked.Run(0.3f);
	TestTrue(TEXT("The invulnerable stands"), Linked.Moved().Size() < 1.0);
	Asc->RemoveActiveGameplayEffect(Link);
	Linked.Push(300.f);
	Linked.Run(0.3f);
	TestTrue(TEXT("... and is pushed again without the link"), Linked.Moved().Y > 20.0);

	FPushedEnemy Dead;
	EnemiesTest::Hit(Dead.Enemy, 10.f * Dead.Enemy->GetHealth()->GetMaxHealth());
	TestTrue(TEXT("Dead"), Dead.Enemy->IsDead());
	Dead.Push(300.f, 200.f);
	Dead.Run(0.05f);
	TestTrue(TEXT("The dead are not pushed"), Dead.Moved().Size() < 1.0 && !Dead.Enemy->GetCharacterMovement()->HasRootMotionSources());
	return true;
}

#endif

// The scavenger's lunge (ServiceRobots R10a, R17d, R17e): an enemy in its way is bitten instead, a human is held and ground for a bone,
// and is free when far enough away or when the robot is staggered.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyGripAbility.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Movement/MovementAttributeSet.h"
#include "Movement/MovementAttributesComponent.h"
#include "Recycling/GivenBonesSubsystem.h"
#include "Tests/BloodTestFixture.h"
#include "Tests/ScavengerTestFixture.h"
#include "Tests/TestEnemies.h"

namespace ScavengerGripTest
{
	/** A scavenger and a player 250 cm in front of it, who bleeds and has 1000 health. */
	struct FGripScene
	{
		const BloodTest::FRulesScope Blood;
		const ScavengerTest::FScene S;
		AEnemyScavenger& Robot;
		ACharacter& Player;
		UHealthComponent* Health = nullptr;

		FGripScene()
			: Robot(S.AddScavenger(FVector::ZeroVector, 0.f, ATestGrippingScavenger::StaticClass()))
			, Player(S.AddPlayer(FVector(250.0, 0.0, 0.0)))
		{
			UAbilitySystemComponent* Asc = NewObject<UAbilitySystemComponent>(&Player);
			Asc->RegisterComponent();
			Health = BloodTest::GiveBlood(Player, *Asc);
			Asc->AddSpawnedAttribute(NewObject<UMovementAttributeSet>(&Player));
			NewObject<UMovementAttributesComponent>(&Player)->RegisterComponent();
			S.F.Tick(0.5f); // both stand on the floor
		}

		const UEnemyGripAbility& Grip() const { return *TestEnemies::Ability<UEnemyGripAbility>(Robot, EnemyTags::Ability_Lunge); }
		bool Lunge() const { return Robot.GetAbilities()->Use(EnemyTags::Ability_Lunge, &Player); }
		bool Until(const EEnemyMeleeState State, const float Seconds) const { return S.Until([this, State] { return Robot.GetMeleeState() == State; }, Seconds); }
		bool Catch() const { return Lunge() && Until(EEnemyMeleeState::Grip, 3.f); }
		float Lost() const { return Health->MaxHealth - Health->GetHealth(); }
		float Speed() const { return Player.GetCharacterMovement()->MaxWalkSpeed; }
		float Bones() const
		{
			float Sum = 0.f;
			for (const FCargoUnits& Units : Robot.GetCargo()->GetHeld())
			{
				Sum += Units.Kind == RecyclingTags::Cargo_Bone ? Units.Amount : 0.f;
			}
			return Sum;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerGrindsHumanTest, "TypicalShooter.ServiceRobots.Scavenger.Grip.OneCycleOneBone", ShootingTest::Flags)
bool FScavengerGrindsHumanTest::RunTest(const FString& Parameters)
{
	const ScavengerGripTest::FGripScene S;
	const float Speed = S.Speed();
	if (!TestTrue(TEXT("It grips"), S.Catch()))
	{
		return false;
	}
	TestEqual(TEXT("The player cannot walk"), S.Speed(), 0.f);
	TestTrue(TEXT("Grinds"), S.Until(EEnemyMeleeState::Grind, S.Grip().GripTime + 0.1f));
	S.S.F.Tick(0.5f * S.Grip().GrindTime - S.Grip().GripTime);
	TestTrue(TEXT("It hurts all the time"), S.Lost() > 0.25f * S.Grip().BiteDamage && S.Lost() < 0.75f * S.Grip().BiteDamage);
	TestEqual(TEXT("No bone yet"), S.Bones(), 0.f);
	TestTrue(TEXT("Lets go"), S.Until(EEnemyMeleeState::LetGo, 0.6f * S.Grip().GrindTime));
	TestEqual(TEXT("All in all one bite"), S.Lost(), S.Grip().BiteDamage, 0.01f);
	TestEqual(TEXT("A bone"), S.Bones(), 1.f);
	TestEqual(TEXT("The player walks again"), S.Speed(), Speed);
	TestFalse(TEXT("Blood on the floor"), S.S.F.World->GetSubsystem<UBloodPuddleSubsystem>()->GetPuddles().IsEmpty());
	TestTrue(TEXT("It stands still, then is ready"), S.Robot.IsAttackLocked() && S.Until(EEnemyMeleeState::Idle, S.Grip().RecoverTime + 0.1f));

	S.Player.SetActorLocation(S.Robot.GetActorLocation() + 250.0 * S.Robot.GetActorForwardVector());
	S.S.F.Tick(S.Grip().Cooldown + 0.1f);
	TestTrue(TEXT("Again"), S.Catch() && S.Until(EEnemyMeleeState::LetGo, S.Grip().GrindTime + 0.1f));
	TestEqual(TEXT("Nobody gives a second bone"), S.Bones(), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerLosesHumanTest, "TypicalShooter.ServiceRobots.Scavenger.Grip.BrokenGivesNothing", ShootingTest::Flags)
bool FScavengerLosesHumanTest::RunTest(const FString& Parameters)
{
	for (const bool bStagger : {false, true})
	{
		const ScavengerGripTest::FGripScene S;
		const float Speed = S.Speed();
		if (!TestTrue(TEXT("It grips"), S.Catch()))
		{
			return false;
		}
		S.S.F.Tick(0.5f * S.Grip().GrindTime);
		if (bStagger)
		{
			S.Robot.FindComponentByClass<UEnemyStaggerComponent>()->Stagger(1.f);
		}
		else
		{
			S.Player.SetActorLocation(S.Player.GetActorLocation() + FVector(0.0, S.Grip().LoseReach, 0.0)); // a dodge
		}
		S.S.F.Tick(0.1f);
		const FString What = bStagger ? TEXT("Staggered: ") : TEXT("Dodged: ");
		TestEqual(What + TEXT("free"), S.Speed(), Speed);
		const float Lost = S.Lost();
		S.S.F.Tick(S.Grip().GrindTime);
		TestEqual(What + TEXT("no more damage"), S.Lost(), Lost);
		TestEqual(What + TEXT("no bone"), S.Bones(), 0.f);
		TestTrue(What + TEXT("the bone is still there"), S.S.F.World->GetSubsystem<UGivenBonesSubsystem>()->HasBone(S.Player));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerBitesWhoIsInTheWayTest, "TypicalShooter.ServiceRobots.Scavenger.Grip.BitesWhoIsInTheWay", ShootingTest::Flags)
bool FScavengerBitesWhoIsInTheWayTest::RunTest(const FString& Parameters)
{
	const ScavengerGripTest::FGripScene S;
	AEnemyCharacter* Other = EnemiesTest::SpawnEnemy(S.S.F, FVector(200.0, -900.0, 100.0), 180.f);
	EnemiesTest::WaitUntilAppeared(S.S.F);
	TestTrue(TEXT("Lunges"), S.Lunge() && S.Until(EEnemyMeleeState::Lunge, 2.f));
	S.Player.SetActorLocation(FVector(250.0, 600.0, S.Player.GetActorLocation().Z)); // dodged
	Other->SetActorLocation(FVector(200.0, 0.0, Other->GetActorLocation().Z));
	const float Before = Other->GetHealth()->GetHealth();
	TestTrue(TEXT("It bites"), S.Until(EEnemyMeleeState::Recover, 3.f));
	TestTrue(TEXT("Who came between is bitten"), Other->GetHealth()->GetHealth() < Before);
	TestEqual(TEXT("The player is not"), S.Lost(), 0.f);
	TestFalse(TEXT("Enemies are not held"), S.Grip().IsGripping());
	return true;
}

#endif

// Tests for the animation blueprint of the hacker's body, ABP_Hacker (Docs/Features/HackerBody.md R5-R7, R10, R11, R17), in
// BP_Enemy_Hacker: it channels sitting, with the open laptop on the floor, and carries it closed in the left hand the rest of
// the time; a hit rocks it above the pelvis away from the shooter; the dead keeps the laptop, gone dark.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Abilities/EnemyChannelAbility.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Materials/MaterialInterface.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesTypesHackerAnimationTest
{
	using RockedEnemies::Bone;

	const TCHAR* const Case = TEXT("interaction");
	const TCHAR* const Lid = TEXT("center_of_mass");

	AEnemyHacker* Spawn(const ShootingTest::FWorldFixture& F, const FVector& Location = FVector::ZeroVector)
	{
		return RockedEnemies::Spawn<AEnemyHacker>(F, EnemyTypesTestContent::Hacker, Location);
	}

	double HeightOf(const AEnemyCharacter& Hacker, const TCHAR* Name)
	{
		return Bone(Hacker, Name).GetLocation().Z;
	}

	/** Where the part of the laptop is in the left hand. */
	FTransform InHand(const AEnemyCharacter& Hacker, const TCHAR* Part)
	{
		return Bone(Hacker, Part).GetRelativeTransform(Bone(Hacker, TEXT("hand_l")));
	}

	/** How far the lid is turned from the case, degrees. */
	double Opened(const AEnemyCharacter& Hacker)
	{
		return FMath::RadiansToDegrees(Bone(Hacker, Case).GetRotation().AngularDistance(Bone(Hacker, Lid).GetRotation()));
	}

	/** What the calm body looks like. */
	struct FCalm
	{
		double Pelvis;
		FTransform Laptop;

		explicit FCalm(const AEnemyCharacter& Hacker) : Pelvis(HeightOf(Hacker, TEXT("pelvis"))), Laptop(InHand(Hacker, Case)) {}

		bool IsShownBy(const AEnemyCharacter& Hacker) const
		{
			return FMath::Abs(HeightOf(Hacker, TEXT("pelvis")) - Pelvis) < 5.0 && InHand(Hacker, Case).Equals(Laptop, 1.0) && Opened(Hacker) < 5.0;
		}

		bool SitsBefore(const AEnemyCharacter& Hacker) const
		{
			return HeightOf(Hacker, TEXT("pelvis")) < Pelvis - 40.0 && HeightOf(Hacker, Case) < Pelvis - 60.0 && Opened(Hacker) > 45.0;
		}
	};

	FString Describe(const AEnemyCharacter& Hacker)
	{
		return FString::Printf(TEXT("pelvis at %.0f, case at %.0f, %.0f cm from the hand, opened by %.0f deg"), HeightOf(Hacker, TEXT("pelvis")),
			HeightOf(Hacker, Case), InHand(Hacker, Case).GetLocation().Size(), Opened(Hacker));
	}

	struct FRocked : RockedEnemies::TRocked<AEnemyHacker>
	{
		FRocked(const FVector& Direction, const float Damage)
			: TRocked(EnemyTypesTestContent::Hacker, TEXT("spine_01"), Direction, Damage) {}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerChannelPoseTest, "TypicalShooter.Enemies.Types.HackerBody.ChannelPose", ShootingTest::Flags)
bool FEnemiesTypesHackerChannelPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesHackerAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyHacker* Hacker = Spawn(F, FVector(0.0, 0.0, 100.0));
	Hacker->GetCharacterMovement()->SetMovementMode(MOVE_Walking); // without a controller it would hang in the fall
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 100.f));
	F.Tick(1.f);
	TestTrue(TEXT("Stands on the floor"), Hacker->GetCharacterMovement()->IsMovingOnGround());
	const FCalm Calm(*Hacker);
	TestTrue(FString::Printf(TEXT("Calm: the closed laptop in the left hand (%s)"), *Describe(*Hacker)),
		Calm.Laptop.GetLocation().Size() < 40.0 && Opened(*Hacker) < 5.0);
	TestTrue(FString::Printf(TEXT("... unarmed, the right hand hangs (%.0f cm above the pelvis)"), HeightOf(*Hacker, TEXT("hand_r")) - Calm.Pelvis),
		HeightOf(*Hacker, TEXT("hand_r")) < Calm.Pelvis + 15.0);

	const UEnemyChannelAbility& Channel = *TestEnemies::Ability<UEnemyChannelAbility>(*Hacker, EnemyTags::Ability_Channel);
	const auto Begin = [&F, Hacker, Target, &Channel]()
	{
		Hacker->GetAbilities()->Use(EnemyTags::Ability_Channel, Target);
		F.Tick(0.7f * Channel.ChannelTime);
	};
	Begin();
	TestTrue(FString::Printf(TEXT("Channels sitting, the open laptop on the floor (%s)"), *Describe(*Hacker)),
		Hacker->GetBody()->GetState() == EEnemyBodyState::Ability && Calm.SitsBefore(*Hacker));
	F.Tick(0.3f * Channel.ChannelTime + Channel.GetUpTime + 0.3f);
	TestTrue(FString::Printf(TEXT("Done: up when it may walk, the laptop closed in the hand (%s)"), *Describe(*Hacker)), Calm.IsShownBy(*Hacker));

	F.Tick(Channel.Cooldown);
	Begin();
	TestTrue(TEXT("Sits down again"), Calm.SitsBefore(*Hacker));
	Hacker->StopAttack();
	F.Tick(Channel.BrokenGetUpTime + 0.3f);
	TestTrue(FString::Printf(TEXT("Broken: up again (%s)"), *Describe(*Hacker)), Calm.IsShownBy(*Hacker));

	const AEnemyHacker* Found = Spawn(F, FVector(0.0, 1000.0, 0.0));
	F.Tick(0.1f);
	Found->GetBody()->OnStateChanged.Broadcast(EEnemyBodyState::Ability, true);
	F.Tick(0.2f);
	TestTrue(FString::Printf(TEXT("Seen for the first time in the channel: sits at once (%s)"), *Describe(*Found)), Calm.SitsBefore(*Found));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerLaptopOfDeadTest, "TypicalShooter.Enemies.Types.HackerBody.DeadKeepsLaptop", ShootingTest::Flags)
bool FEnemiesTypesHackerLaptopOfDeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesHackerAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyHacker* Hacker = Spawn(F, FVector(0.0, 0.0, 100.0));
	F.Tick(0.5f);
	const auto Glow = [](const UStaticMeshComponent& Part)
	{
		float Value = -1.f;
		Part.GetMaterial(0)->GetScalarParameterValue(FName(TEXT("EmissiveStrength")), Value);
		return Value;
	};
	const auto FromHand = [Hacker](const UStaticMeshComponent& Part)
	{
		return Part.GetComponentTransform().GetRelativeTransform(Hacker->GetMesh()->GetSocketTransform(TEXT("hand_l")));
	};
	TArray<const UStaticMeshComponent*> Parts;
	TArray<FTransform> Held;
	for (const UActorComponent* Component : Hacker->GetComponents())
	{
		const UStaticMeshComponent* Part = Cast<UStaticMeshComponent>(Component);
		if (Part && Part->GetAttachParent() == Hacker->GetMesh() && (Part->GetAttachSocketName() == Case || Part->GetAttachSocketName() == Lid))
		{
			Parts.Add(Part);
			Held.Add(FromHand(*Part));
			TestTrue(Part->GetName() + TEXT(" glows"), Glow(*Part) > 0.f);
		}
	}
	TestEqual(TEXT("The case and the lid"), Parts.Num(), 2);

	EnemiesTest::Hit(Hacker, 10.f * Hacker->GetHealth()->GetMaxHealth());
	F.Tick(1.f);
	TestTrue(TEXT("Falls as a ragdoll"), Hacker->GetDeathRagdoll()->IsRagdolling());
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		const FTransform Now = FromHand(*Parts[Index]);
		TestTrue(FString::Printf(TEXT("%s stays in the hand (%s, was %s)"), *Parts[Index]->GetName(), *Now.GetLocation().ToString(),
			*Held[Index].GetLocation().ToString()), Now.Equals(Held[Index], 1.0));
		TestEqual(Parts[Index]->GetName() + TEXT(" went dark"), Glow(*Parts[Index]), 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerRocksTest, "TypicalShooter.Enemies.Types.HackerBody.RocksFromHits", ShootingTest::Flags)
bool FEnemiesTypesHackerRocksTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesHackerAnimationTest;
	{
		const FRocked FromFront(FVector(-1.0, 0.0, 0.0), 5.f);
		TestTrue(TEXT("Both play the same pose before the hit shows"), FromFront.Turned(TEXT("spine_01")) < 0.1);
		FromFront.F.Tick(0.15f);
		const FVector Head = FromFront.Moved(TEXT("head"));
		TestTrue(FString::Printf(TEXT("A shot from the front throws the head back (%s)"), *Head.ToString()), Head.X < -1.0 && FMath::Abs(Head.Y) < 0.5);
		for (const TCHAR* Stays : {TEXT("pelvis"), TEXT("foot_l"), TEXT("foot_r")})
		{
			TestTrue(FString::Printf(TEXT("... %s stays"), Stays), FromFront.Moved(Stays).IsNearlyZero(0.1));
		}
		const double Body = FromFront.Turned(TEXT("spine_01"));
		TestTrue(FString::Printf(TEXT("... the head is late (%.2f of %.2f deg)"), FromFront.Turned(TEXT("head")), Body),
			FromFront.Turned(TEXT("head")) < 0.8 * Body);
		TestTrue(TEXT("... the laptop stays in the rocked hand"), InHand(*FromFront.Hit, Case).Equals(InHand(*FromFront.Still, Case), 0.1));
		FromFront.F.Tick(6.f);
		TestTrue(FString::Printf(TEXT("... and it dies out (%.2f deg)"), FromFront.Turned(TEXT("spine_01"))), FromFront.Turned(TEXT("spine_01")) < 0.5);

		for (const AEnemyHacker* Hacker : {FromFront.Hit, FromFront.Still})
		{
			Hacker->GetBody()->OnStateChanged.Broadcast(EEnemyBodyState::Ability, true);
		}
		FromFront.F.Tick(0.5f);
		FromFront.Push(FVector(-1.0, 0.0, 0.0), 5.f);
		FromFront.F.Tick(0.15f);
		TestTrue(FString::Printf(TEXT("Rocks sitting too (%s)"), *FromFront.Moved(TEXT("head")).ToString()), FromFront.Moved(TEXT("head")).X < -1.0);
		TestTrue(TEXT("... the laptop stands still on the floor"), FromFront.Moved(Case).IsNearlyZero(0.1));

		FromFront.Hit->GetBody()->OnStateChanged.Broadcast(EEnemyBodyState::Death, false);
		FromFront.Still->GetBody()->OnStateChanged.Broadcast(EEnemyBodyState::Death, false);
		FromFront.F.Tick(6.f);
		FromFront.Push(FVector(-1.0, 0.0, 0.0), 50.f);
		FromFront.F.Tick(0.15f);
		TestTrue(TEXT("A hit does not rock the dead"), FromFront.Turned(TEXT("spine_01")) < 0.5);
	}
	const FRocked FromLeft(FVector(0.0, 1.0, 0.0), 5.f);
	FromLeft.F.Tick(0.15f);
	TestTrue(TEXT("A shot from the left throws it to the right"), FromLeft.Moved(TEXT("head")).Y > 1.0);

	const double Weak = FRocked(FVector(-1.0, 0.0, 0.0), 2.f).Peak(1.f);
	const double Strong = FRocked(FVector(-1.0, 0.0, 0.0), 5.f).Peak(1.f);
	const double Huge = FRocked(FVector(-1.0, 0.0, 0.0), 1000.f).Peak(2.f);
	TestTrue(FString::Printf(TEXT("The harder the hit, the further (%.1f, %.1f deg)"), Weak, Strong), Strong > 1.5 * Weak && Weak > 0.0);
	TestTrue(FString::Printf(TEXT("... but never far (%.1f)"), Huge), Huge > Strong && Huge < 12.0);
	return true;
}

#endif

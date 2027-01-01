// Tests for what the scavenger's body shows (Docs/Features/ScavengerBody.md): the phases of the bite on its cheeks and legs, the
// walk and the gallop, the arrival, and that the other machines see the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Types/EnemyCyberDog.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesScavengerAnimationTest
{
	using RockedEnemies::Bone;
	using RockedEnemies::Frame;

	AEnemyCyberDog* Spawn(const ShootingTest::FWorldFixture& F)
	{
		AEnemyCyberDog* Robot = RockedEnemies::Spawn<AEnemyCyberDog>(F, EnemyTypesTestContent::Scavenger);
		F.Tick(0.5f);
		return Robot;
	}

	/** Degrees the left cheek of the shredder is turned out of its shut place. */
	double CheeksOpen(const AEnemyCharacter& Robot)
	{
		const FReferenceSkeleton& Bones = Robot.GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton();
		const FQuat Shut = Bones.GetRefBonePose()[Bones.FindBoneIndex(TEXT("cheek_l"))].GetRotation();
		const FQuat Now = Bone(Robot, TEXT("cheek_l")).GetRelativeTransform(Bone(Robot, TEXT("head"))).GetRotation();
		return FMath::RadiansToDegrees(Now.AngularDistance(Shut));
	}

	/** Over the floor it stands on, cm. */
	double ChestHeight(const AEnemyCharacter& Robot)
	{
		return Bone(Robot, TEXT("spine_01")).GetLocation().Z - Robot.GetMesh()->GetComponentLocation().Z;
	}

	/** How far along its way a front foot travels within Seconds at Speed. */
	double FootTravel(const ShootingTest::FWorldFixture& F, AEnemyCyberDog& Robot, const float Speed, const float Seconds)
	{
		double Least = MAX_dbl;
		double Most = -MAX_dbl;
		for (float Time = 0.f; Time < Seconds; Time += Frame)
		{
			Robot.GetCharacterMovement()->Velocity = FVector(Speed, 0.0, 0.0);
			F.Tick(Frame, Frame);
			const double Foot = Bone(Robot, TEXT("hand_l")).GetLocation().X;
			Least = FMath::Min(Least, Foot);
			Most = FMath::Max(Most, Foot);
		}
		return Most - Least;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerAttackPoseTest, "TypicalShooter.Enemies.Types.Scavenger.AttackPose", ShootingTest::Flags)
bool FEnemiesScavengerAttackPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesScavengerAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCyberDog* Robot = Spawn(F);
	const double CalmChest = ChestHeight(*Robot);
	const double CalmFoot = Bone(*Robot, TEXT("hand_l")).GetLocation().X;
	TestTrue(FString::Printf(TEXT("Calm: the cheeks are shut (%.1f deg)"), CheeksOpen(*Robot)), CheeksOpen(*Robot) < 2.0);

	Robot->SetMeleeState(EEnemyMeleeState::WindUp, 0.6f);
	F.Tick(0.55f, Frame);
	TestTrue(FString::Printf(TEXT("The wind-up: crouched (%.1f, stood at %.1f cm)"), ChestHeight(*Robot), CalmChest), ChestHeight(*Robot) < CalmChest - 8.0);
	TestTrue(FString::Printf(TEXT("... the cheeks apart (%.0f deg)"), CheeksOpen(*Robot)), CheeksOpen(*Robot) > 12.0);

	Robot->SetMeleeState(EEnemyMeleeState::Lunge, 0.5f);
	F.Tick(0.3f, Frame);
	const double LeapFoot = Bone(*Robot, TEXT("hand_l")).GetLocation().X;
	TestTrue(FString::Printf(TEXT("The lunge: the front feet ahead (%.0f, were %.0f cm)"), LeapFoot, CalmFoot), LeapFoot > CalmFoot + 8.0);
	TestTrue(FString::Printf(TEXT("... the cheeks wide (%.0f deg)"), CheeksOpen(*Robot)), CheeksOpen(*Robot) > 20.0);

	Robot->SetMeleeState(EEnemyMeleeState::Recover, 1.2f);
	F.Tick(0.3f, Frame);
	TestTrue(FString::Printf(TEXT("The bite: the cheeks are shut on the prey (%.0f deg)"), CheeksOpen(*Robot)), CheeksOpen(*Robot) < 8.0);
	F.Tick(0.9f, Frame);
	Robot->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	F.Tick(0.4f, Frame);
	TestTrue(FString::Printf(TEXT("Then it stands again (%.1f cm)"), ChestHeight(*Robot)), FMath::Abs(ChestHeight(*Robot) - CalmChest) < 3.0);

	Robot->SetMeleeState(EEnemyMeleeState::WindUp, 1.8f);
	F.Tick(0.55f, Frame);
	const double Early = ChestHeight(*Robot);
	F.Tick(1.1f, Frame);
	TestTrue(FString::Printf(TEXT("A longer wind-up crouches slower (%.1f, then %.1f cm)"), Early, ChestHeight(*Robot)), ChestHeight(*Robot) < Early - 4.0);
	Robot->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	F.Tick(0.4f, Frame);
	TestTrue(TEXT("A broken attack: it stands"), FMath::Abs(ChestHeight(*Robot) - CalmChest) < 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerMovesTest, "TypicalShooter.Enemies.Types.Scavenger.Moves", ShootingTest::Flags)
bool FEnemiesScavengerMovesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesScavengerAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCyberDog* Robot = Spawn(F);
	const double Stand = FootTravel(F, *Robot, 0.f, 1.f);
	FootTravel(F, *Robot, 150.f, 0.4f);
	const double Walk = FootTravel(F, *Robot, 150.f, 1.f);
	const float Fast = Robot->GetCharacterMovement()->MaxWalkSpeed;
	FootTravel(F, *Robot, Fast, 0.4f);
	const double Run = FootTravel(F, *Robot, Fast, 1.f);
	TestTrue(FString::Printf(TEXT("Stands on its feet (%.1f cm)"), Stand), Stand < 3.0);
	TestTrue(FString::Printf(TEXT("Walks (%.0f cm a step)"), Walk), Walk > 30.0);
	TestTrue(FString::Printf(TEXT("Gallops with longer steps (%.0f cm)"), Run), Run > Walk + 5.0);

	Robot->GetCharacterMovement()->StopMovementImmediately();
	F.Tick(0.6f, Frame);
	const double Calm = ChestHeight(*Robot);
	Robot->ArriveSummoned();
	F.Tick(0.05f, Frame);
	TestTrue(FString::Printf(TEXT("Arrives folded (%.1f, stands at %.1f cm)"), ChestHeight(*Robot), Calm), ChestHeight(*Robot) < Calm - 12.0);
	F.Tick(Robot->ArriveTime + 0.3f, Frame);
	TestTrue(FString::Printf(TEXT("... and stands (%.1f cm)"), ChestHeight(*Robot)), FMath::Abs(ChestHeight(*Robot) - Calm) < 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerLiesDownTest, "TypicalShooter.Enemies.Types.Scavenger.DiesDownToTheFloor", ShootingTest::Flags)
bool FEnemiesScavengerLiesDownTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesScavengerAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCyberDog* Robot = Spawn(F);
	const double Calm = ChestHeight(*Robot);
	Robot->SetActorLocation(FVector(0.0, 0.0, 50.0));
	F.Tick(0.3f, Frame);
	EnemiesTest::Hit(Robot, 10000.f);
	F.Tick(1.6f, Frame);
	TestTrue(FString::Printf(TEXT("The trunk lies (%.1f, stood at %.1f cm)"), ChestHeight(*Robot), Calm), ChestHeight(*Robot) < 0.35 * Calm);
	for (const TCHAR* Foot : {TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r")})
	{
		const double Height = Bone(*Robot, Foot).GetLocation().Z - Robot->GetMesh()->GetComponentLocation().Z;
		TestTrue(FString::Printf(TEXT("... and %s does not hang over the floor (%.1f cm)"), Foot, Height), Height < 12.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerReplicatesTest, "TypicalShooter.Enemies.Types.Scavenger.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesScavengerReplicatesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesScavengerAnimationTest;
	const auto Melee = [](AEnemyCharacter& Enemy) -> AEnemyCyberDog& { return *CastChecked<AEnemyCyberDog>(&Enemy); };
	return EnemyBodyStateScenarios::TestShown(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger),
	{
		{TEXT("the wind-up: the cheeks apart"), [Melee](AEnemyCharacter& Enemy) { Melee(Enemy).SetMeleeState(EEnemyMeleeState::WindUp, 0.6f); },
			[](const AEnemyCharacter& Copy) { return CheeksOpen(Copy) > 12.0; }},
		{TEXT("the bite: the cheeks shut"), [Melee](AEnemyCharacter& Enemy) { Melee(Enemy).SetMeleeState(EEnemyMeleeState::Recover, 1.2f); },
			[](const AEnemyCharacter& Copy) { return CheeksOpen(Copy) < 8.0; }},
		{TEXT("the arrival: folded, low over the floor"), [Melee](AEnemyCharacter& Enemy) { Melee(Enemy).ArriveSummoned(); },
			[](const AEnemyCharacter& Copy) { return ChestHeight(Copy) < 42.0; }},
		{TEXT("the death: it falls to pieces"), [](AEnemyCharacter& Enemy) { EnemiesTest::Hit(&Enemy, 10000.f); },
			[](const AEnemyCharacter& Copy) { return EnemiesDeathPartsTest::ShowsParts(Copy); }},
	});
}

#endif

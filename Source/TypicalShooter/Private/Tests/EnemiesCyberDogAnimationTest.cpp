// Tests for the animation blueprint of the cyber dog's body, ABP_RoboHound (Docs/Features/RoboHoundBody.md R6, R7, R9, R12), in
// BP_Enemy_CyberDog, by the place of the bones: it crouches with its jaws open, stretches in the lunge, snaps them shut and
// gets back, rises when summoned and gallops; an attack's clip lasts as long as its phase; a client sees the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Types/EnemyCyberDog.h"
#include "Materials/MaterialInterface.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesCyberDogAnimationTest
{
	using RockedEnemies::Bone;
	using RockedEnemies::Frame;

	AEnemyCyberDog* Spawn(const ShootingTest::FWorldFixture& F)
	{
		AEnemyCyberDog* Dog = RockedEnemies::Spawn<AEnemyCyberDog>(F, EnemyTypesTestContent::CyberDog);
		F.Tick(0.5f);
		return Dog;
	}

	/** Degrees between the jaw and the head. */
	double JawsOpen(const AEnemyCharacter& Dog)
	{
		const FVector Jaw = Bone(Dog, TEXT("jaw")).GetUnitAxis(EAxis::Y);
		const FVector Head = Bone(Dog, TEXT("head")).GetUnitAxis(EAxis::Y);
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Jaw.Dot(Head), -1.0, 1.0)));
	}

	double ChestHeight(const AEnemyCharacter& Dog)
	{
		return Bone(Dog, TEXT("spine_02")).GetLocation().Z;
	}

	/** How far along its way a front paw travels within Seconds at Speed. */
	double PawTravel(const ShootingTest::FWorldFixture& F, AEnemyCyberDog& Dog, const float Speed, const float Seconds)
	{
		double Least = MAX_dbl;
		double Most = -MAX_dbl;
		for (float Time = 0.f; Time < Seconds; Time += Frame)
		{
			Dog.GetCharacterMovement()->Velocity = FVector(Speed, 0.0, 0.0);
			F.Tick(Frame, Frame);
			const double Paw = Bone(Dog, TEXT("paw_f_l")).GetLocation().X;
			Least = FMath::Min(Least, Paw);
			Most = FMath::Max(Most, Paw);
		}
		return Most - Least;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogAttackPoseTest, "TypicalShooter.Enemies.Types.CyberDog.AttackPose", ShootingTest::Flags)
bool FEnemiesCyberDogAttackPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCyberDog* Dog = Spawn(F);
	const double CalmJaws = JawsOpen(*Dog);
	const double CalmChest = ChestHeight(*Dog);
	const double CalmPaw = Bone(*Dog, TEXT("paw_f_l")).GetLocation().X;

	Dog->SetMeleeState(EEnemyMeleeState::WindUp, 0.6f);
	F.Tick(0.55f, Frame);
	TestTrue(FString::Printf(TEXT("The wind-up: crouched (%.1f, stood at %.1f cm)"), ChestHeight(*Dog), CalmChest), ChestHeight(*Dog) < CalmChest - 8.0);
	TestTrue(FString::Printf(TEXT("... its jaws open (%.0f, were %.0f deg)"), JawsOpen(*Dog), CalmJaws), JawsOpen(*Dog) > CalmJaws + 20.0);

	Dog->SetMeleeState(EEnemyMeleeState::Lunge, 0.5f);
	F.Tick(0.3f, Frame);
	const double LeapPaw = Bone(*Dog, TEXT("paw_f_l")).GetLocation().X;
	TestTrue(FString::Printf(TEXT("The lunge: paws ahead (%.0f, were %.0f cm)"), LeapPaw, CalmPaw), LeapPaw > CalmPaw + 15.0);
	TestTrue(TEXT("... still with open jaws"), JawsOpen(*Dog) > CalmJaws + 20.0);

	Dog->SetMeleeState(EEnemyMeleeState::Recover, 1.2f);
	F.Tick(0.3f, Frame);
	TestTrue(FString::Printf(TEXT("The bite: jaws shut (%.0f deg)"), JawsOpen(*Dog)), JawsOpen(*Dog) < CalmJaws + 8.0);
	F.Tick(0.9f, Frame);
	Dog->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	F.Tick(0.4f, Frame);
	TestTrue(FString::Printf(TEXT("Then it stands again (%.1f cm)"), ChestHeight(*Dog)), FMath::Abs(ChestHeight(*Dog) - CalmChest) < 3.0);

	Dog->SetMeleeState(EEnemyMeleeState::WindUp, 1.8f);
	F.Tick(0.55f, Frame);
	const double Early = ChestHeight(*Dog);
	F.Tick(1.1f, Frame);
	TestTrue(FString::Printf(TEXT("A longer wind-up crouches slower (%.1f, then %.1f cm)"), Early, ChestHeight(*Dog)), ChestHeight(*Dog) < Early - 4.0);
	Dog->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	F.Tick(0.4f, Frame);
	TestTrue(TEXT("A broken attack: it stands"), FMath::Abs(ChestHeight(*Dog) - CalmChest) < 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogMovesTest, "TypicalShooter.Enemies.Types.CyberDog.Moves", ShootingTest::Flags)
bool FEnemiesCyberDogMovesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCyberDog* Dog = Spawn(F);
	const double Stand = PawTravel(F, *Dog, 0.f, 1.f);
	PawTravel(F, *Dog, 150.f, 0.4f);
	const double Walk = PawTravel(F, *Dog, 150.f, 1.f);
	const float Fast = Dog->GetCharacterMovement()->MaxWalkSpeed;
	PawTravel(F, *Dog, Fast, 0.4f);
	const double Run = PawTravel(F, *Dog, Fast, 1.f);
	TestTrue(FString::Printf(TEXT("Stands on its paws (%.1f cm)"), Stand), Stand < 3.0);
	TestTrue(FString::Printf(TEXT("Walks (%.0f cm a step)"), Walk), Walk > 30.0);
	TestTrue(FString::Printf(TEXT("Gallops with longer steps (%.0f cm)"), Run), Run > Walk + 10.0);

	Dog->GetCharacterMovement()->StopMovementImmediately();
	F.Tick(0.6f, Frame);
	const double Calm = ChestHeight(*Dog);
	Dog->ArriveSummoned();
	F.Tick(0.05f, Frame);
	TestTrue(FString::Printf(TEXT("Summoned: rises from the floor (%.1f, stands at %.1f cm)"), ChestHeight(*Dog), Calm), ChestHeight(*Dog) < Calm - 12.0);
	F.Tick(Dog->ArriveTime + 0.3f, Frame);
	TestTrue(FString::Printf(TEXT("... and stands (%.1f cm)"), ChestHeight(*Dog)), FMath::Abs(ChestHeight(*Dog) - Calm) < 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogReplicatesTest, "TypicalShooter.Enemies.Types.CyberDog.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesCyberDogReplicatesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogAnimationTest;
	const auto Dog = [](AEnemyCharacter& Enemy) -> AEnemyCyberDog& { return *CastChecked<AEnemyCyberDog>(&Enemy); };
	return EnemyBodyStateScenarios::TestShown(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::CyberDog),
	{
		{TEXT("the wind-up: open jaws"), [Dog](AEnemyCharacter& Enemy) { Dog(Enemy).SetMeleeState(EEnemyMeleeState::WindUp, 0.6f); },
			[](const AEnemyCharacter& Copy) { return JawsOpen(Copy) > 30.0; }},
		{TEXT("the bite: jaws shut"), [Dog](AEnemyCharacter& Enemy) { Dog(Enemy).SetMeleeState(EEnemyMeleeState::Recover, 1.2f); },
			[](const AEnemyCharacter& Copy) { return JawsOpen(Copy) < 15.0; }},
		{TEXT("the arrival: low on the floor"), [Dog](AEnemyCharacter& Enemy) { Dog(Enemy).ArriveSummoned(); },
			[](const AEnemyCharacter& Copy) { return ChestHeight(Copy) < 5.0; }},
		{TEXT("the death: a dark ragdoll"), [](AEnemyCharacter& Enemy) { EnemiesTest::Hit(&Enemy, 10000.f); },
			[](const AEnemyCharacter& Copy)
			{
				float Glow = -1.f;
				Copy.GetMesh()->GetMaterial(0)->GetScalarParameterValue(FName(TEXT("EmissiveStrength")), Glow);
				return Glow == 0.f && Copy.GetMesh()->IsAnySimulatingPhysics();
			}},
	});
}

#endif

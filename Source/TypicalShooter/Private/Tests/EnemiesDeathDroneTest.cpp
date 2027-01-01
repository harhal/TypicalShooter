// The imp drone dies on its legs or in the air (Docs/Features/DeathEffects.md R6): its legs give way one by one, or it loses its
// lift, tumbles and hits the floor; in the hand-edited blueprints.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "AnimationRuntime.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemyBodyBlueprint.h"

namespace EnemiesDeathDroneTest
{
	constexpr float Frame = 1.f / 60.f;
	/** Farther than this in one frame a limb did not jerk, it jumped; cm. */
	constexpr double Snap = 16.0;
	/** Nothing of a lying drone is higher, cm over the floor. */
	constexpr double Low = 65.0;
	/** ... nor deeper in the floor. */
	constexpr double Deep = -12.0;
	const TCHAR* const Limbs[] = {TEXT("body"), TEXT("leg_l1_claw"), TEXT("leg_l4_claw"), TEXT("leg_r1_claw"), TEXT("leg_r4_claw"), TEXT("rotor_fl"), TEXT("rotor_br")};

	/** Over the floor at 0, from where the body of the drone stands. */
	TArray<FVector> PoseOf(const AEnemyCharacter& Drone)
	{
		TArray<FVector> Pose;
		for (const TCHAR* Limb : Limbs)
		{
			Pose.Add(Drone.GetMesh()->GetBoneLocation(Limb) - Drone.GetMesh()->GetComponentLocation());
		}
		return Pose;
	}

	/** The longest way a limb goes in the body's own space in one frame of the next Time seconds, cm. */
	double LongestStep(const ShootingTest::FWorldFixture& F, const AEnemyCharacter& Drone, const float Time)
	{
		double Longest = 0.0;
		TArray<FVector> Pose = PoseOf(Drone);
		for (float Passed = 0.f; Passed < Time; Passed += Frame)
		{
			F.Tick(Frame, Frame);
			const TArray<FVector> Next = PoseOf(Drone);
			for (int32 Limb = 0; Limb < Pose.Num(); ++Limb)
			{
				Longest = FMath::Max(Longest, FVector::Dist(Pose[Limb], Next[Limb]));
			}
			Pose = Next;
		}
		return Longest;
	}

	/** How far the drone's body is turned over, degrees. */
	double TiltOf(const AEnemyCharacter& Drone)
	{
		const USkeletalMeshComponent& Mesh = *Drone.GetMesh();
		const int32 Bone = Mesh.GetBoneIndex(TEXT("body"));
		const FTransform Rest = FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh.GetSkeletalMeshAsset()->GetRefSkeleton(), Bone);
		const FVector Up = Mesh.GetBoneTransform(Bone).TransformVectorNoScale(Rest.InverseTransformVectorNoScale(FVector::UpVector));
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Up.Z, -1.0, 1.0)));
	}

	/** The lit cube in its tank: glow only, it can't burn away with the body. */
	bool ShowsMarker(const AEnemyCharacter& Drone)
	{
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(&Drone);
		return Spots.ContainsByPredicate([](const UEnemyWeakSpotComponent* Spot) { return Spot->GetMarker() && Spot->GetMarker()->IsVisible(); });
	}

	void TestLies(FAutomationTestBase& Test, const AEnemyCharacter& Drone)
	{
		for (const TCHAR* Limb : Limbs)
		{
			const double Height = Drone.GetMesh()->GetBoneLocation(Limb).Z;
			Test.TestTrue(FString::Printf(TEXT("%s lies on the floor (%.0f cm)"), Limb, Height), Height < Low && Height > Deep);
		}
	}

	AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, const double Height, const EImpDroneMode Mode)
	{
		EnemiesTest::SpawnFloor(F);
		AEnemyCharacter* Drone = EnemyBodyBlueprint::Spawn(F, EnemyTypesTestContent::ImpDrone);
		Drone->SetActorLocation(FVector(0.0, 0.0, Height + Drone->GetSimpleCollisionHalfHeight()));
		Drone->GetCharacterMovement()->SetMovementMode(Mode == EImpDroneMode::Stealth ? MOVE_Walking : MOVE_Flying);
		CastChecked<AEnemyImpDrone>(Drone)->SetMode(Mode);
		F.Tick(0.3f);
		return Drone;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathDroneStandsTest, "TypicalShooter.Enemies.Death.DroneBreaksDownOnItsLegs", ShootingTest::Flags)
bool FEnemiesDeathDroneStandsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathDroneTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCharacter* Drone = Spawn(F, 0.0, EImpDroneMode::Stealth);
	TestTrue(TEXT("Alive it stands upright"), TiltOf(*Drone) < 10.0);
	TestTrue(TEXT("Alive its weak spot is marked"), ShowsMarker(*Drone));
	EnemiesTest::Hit(Drone, 1000.f);
	TestTrue(TEXT("It is down at once"), Drone->GetDeath()->IsDown());
	TestFalse(TEXT("The marker of its weak spot is out"), ShowsMarker(*Drone));
	const double Jump = LongestStep(F, *Drone, 0.25f);
	TestTrue(FString::Printf(TEXT("It falls out of its pose without a jump (%.1f cm in a frame)"), Jump), Jump < Snap);
	TestFalse(TEXT("No ragdoll"), Drone->GetDeathRagdoll()->IsRagdolling());
	double Tilt = 0.0;
	for (float Passed = 0.f; Passed < 0.6f; Passed += Frame)
	{
		F.Tick(Frame, Frame);
		Tilt = FMath::Max(Tilt, TiltOf(*Drone));
	}
	TestTrue(FString::Printf(TEXT("One side of its legs gives way first, it keels over (%.0f deg)"), Tilt), Tilt > 30.0);
	F.Tick(0.4f);
	TestLies(*this, *Drone);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathDroneFliesTest, "TypicalShooter.Enemies.Death.DroneFallsOutOfTheAir", ShootingTest::Flags)
bool FEnemiesDeathDroneFliesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathDroneTest;
	for (const double Height : {150.0, 350.0}) // the flight's lowest and highest
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyCharacter* Drone = Spawn(F, Height, EImpDroneMode::Active);
		EnemiesTest::Hit(Drone, 1000.f);
		TestTrue(TEXT("It falls"), Drone->GetDeath()->IsFalling());
		TestFalse(TEXT("The marker of its weak spot is out"), ShowsMarker(*Drone));
		const double Jump = LongestStep(F, *Drone, 0.2f);
		TestTrue(FString::Printf(TEXT("%.0f cm: it loses its lift without a jump (%.1f cm in a frame)"), Height, Jump), Jump < Snap);
		TestFalse(TEXT("It does not fall apart in the air"), EnemiesDeathPartsTest::ShowsParts(*Drone));
		const TWeakObjectPtr<AEnemyCharacter> Body = Drone;
		double Tilt = 0.0;
		for (int32 Step = 0; Step < 120 && Body.IsValid() && !Body->GetDeath()->IsDown(); ++Step)
		{
			Tilt = TiltOf(*Drone);
			F.Tick(Frame, Frame);
		}
		if (!TestTrue(TEXT("It came down"), Body.IsValid() && Body->GetDeath()->IsDown()))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%.0f cm: it tumbles (%.0f deg)"), Height, Tilt), Tilt > 50.0);
		TestTrue(TEXT("It meets the floor whole"), Body->GetMesh()->IsVisible());
		F.Tick(0.1f);
		TestTrue(FString::Printf(TEXT("%.0f cm: it is still on its side when it hits the floor (%.0f deg)"), Height, TiltOf(*Drone)), TiltOf(*Drone) > 50.0);
		TestTrue(TEXT("... and falls apart there"), EnemiesDeathPartsTest::ShowsParts(*Drone));
		F.Tick(1.1f);
		TestLies(*this, *Drone);
	}
	return true;
}

#endif

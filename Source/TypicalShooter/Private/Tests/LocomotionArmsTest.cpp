// Procedural first person arms motion (Docs/Features/Locomotion.md, R13, iteration 7b): walk bob scaled by speed,
// sway lagging behind the look, a lowered sprint pose blended in and out. The arms ABP applies the pose.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/FirstPersonArmsMotion.h"
#include "Movement/MovementTags.h"
#include "Tests/ShootingTestFixture.h"

namespace LocomotionArmsTest
{
	FFirstPersonArmsSettings TestSettings()
	{
		FFirstPersonArmsSettings Settings;
		Settings.BobStride = 300.f;
		Settings.BobAmplitude = FVector(0.f, 0.6f, 0.4f);
		Settings.ReferenceSpeed = 600.f;
		Settings.MaxBobScale = 1.5f;
		Settings.BobBlendSpeed = 6.f;
		Settings.SwayPerLookRate = 0.02f;
		Settings.SwayMax = 4.f;
		Settings.SwayBlendSpeed = 8.f;
		Settings.SprintOffset = FVector(-2.f, 0.f, -4.f);
		Settings.SprintRotation = FRotator(-10.f, 12.f, 0.f);
		Settings.SprintBlendSpeed = 8.f;
		return Settings;
	}

	FLocomotionAnimState Moving(const float Speed, const bool bSprinting = false)
	{
		FLocomotionAnimState State;
		State.GroundSpeed = Speed;
		State.bIsMoving = Speed > 10.f;
		State.bOnGround = true;
		if (bSprinting)
		{
			State.MovementStates.AddTag(MovementTags::Movement_State_Sprinting);
		}
		return State;
	}

	/** Steps the arms for Seconds at 60 fps; returns the largest |side offset| seen. */
	float Simulate(FFirstPersonArmsPose& Pose, const FLocomotionAnimState& State, const float Seconds,
		const FRotator& LookPerFrame = FRotator::ZeroRotator, const FFirstPersonArmsSettings& Settings = TestSettings())
	{
		float MaxSide = 0.f;
		for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += 1.f / 60.f)
		{
			Pose = FirstPersonArmsMotion::Step(Pose, State, LookPerFrame, 1.f / 60.f, Settings);
			MaxSide = FMath::Max(MaxSide, static_cast<float>(FMath::Abs(Pose.Offset.Y)));
		}
		return MaxSide;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionArmsBobTest, "TypicalShooter.Locomotion.Arms.Bob", ShootingTest::Flags)
bool FLocomotionArmsBobTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionArmsTest;
	FFirstPersonArmsPose Pose;
	TestEqual(TEXT("Standing: no bob"), Simulate(Pose, Moving(0.f), 1.f), 0.f, 0.01f);

	FFirstPersonArmsPose Walk;
	Simulate(Walk, Moving(300.f), 1.f);
	const float WalkBob = Simulate(Walk, Moving(300.f), 2.f);
	FFirstPersonArmsPose Run;
	Simulate(Run, Moving(600.f), 1.f);
	const float RunBob = Simulate(Run, Moving(600.f), 2.f);
	TestTrue(FString::Printf(TEXT("Walking bobs (%.2f)"), WalkBob), WalkBob > 0.1f);
	TestTrue(FString::Printf(TEXT("Faster bobs more (%.2f > %.2f)"), RunBob, WalkBob), RunBob > WalkBob * 1.5f);

	Simulate(Run, Moving(0.f), 2.f);
	TestEqual(TEXT("Bob fades out after stopping"), static_cast<float>(Run.Offset.Size()), 0.f, 0.05f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionArmsSwayTest, "TypicalShooter.Locomotion.Arms.Sway", ShootingTest::Flags)
bool FLocomotionArmsSwayTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionArmsTest;
	const FFirstPersonArmsSettings Settings = TestSettings();
	FFirstPersonArmsPose Pose;
	Simulate(Pose, Moving(0.f), 0.3f, FRotator(0.f, 3.f, 0.f)); // turning right, 180 degrees per second
	TestTrue(FString::Printf(TEXT("Arms lag behind a right turn (yaw %.2f)"), Pose.Rotation.Yaw), Pose.Rotation.Yaw < -0.5f);
	TestTrue(TEXT("Sway is bounded"), FMath::Abs(Pose.Rotation.Yaw) <= Settings.SwayMax + 0.01f);

	Simulate(Pose, Moving(0.f), 1.f);
	TestEqual(TEXT("Sway returns after the turn"), static_cast<float>(Pose.Rotation.Yaw), 0.f, 0.05f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionArmsSprintTest, "TypicalShooter.Locomotion.Arms.SprintPose", ShootingTest::Flags)
bool FLocomotionArmsSprintTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionArmsTest;
	const FFirstPersonArmsSettings Settings = TestSettings();
	FFirstPersonArmsPose Pose;
	Simulate(Pose, Moving(0.f, true), 0.05f);
	TestTrue(TEXT("Sprint pose blends in"), Pose.SprintAlpha > 0.f && Pose.SprintAlpha < 0.9f);
	Simulate(Pose, Moving(0.f, true), 1.f);
	TestEqual(TEXT("Sprint pose fully in"), Pose.SprintAlpha, 1.f, 0.01f);
	TestEqual(TEXT("Arms take the sprint rotation"), static_cast<float>(Pose.Rotation.Pitch), static_cast<float>(Settings.SprintRotation.Pitch), 0.1f);
	TestEqual(TEXT("Arms take the sprint offset"), static_cast<float>(Pose.Offset.Z), static_cast<float>(Settings.SprintOffset.Z), 0.1f);

	Simulate(Pose, Moving(0.f), 1.f);
	TestEqual(TEXT("Sprint pose blends out"), Pose.SprintAlpha, 0.f, 0.01f);
	return true;
}

#endif

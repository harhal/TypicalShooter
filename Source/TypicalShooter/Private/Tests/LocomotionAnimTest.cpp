// Locomotion animation state (Docs/Features/Locomotion.md, iteration 3): what the animation blueprints read —
// speed, movement direction relative to the body with hysteresis between cardinal directions, ground / air, aim,
// active movement states.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/LocomotionAnimState.h"
#include "Tests/LocomotionTestFixture.h"

namespace LocomotionAnimTest
{
	FLocomotionAnimInputs MakeInputs(const FVector& Velocity, const float ActorYaw = 0.f)
	{
		FLocomotionAnimInputs Inputs;
		Inputs.Velocity = Velocity;
		Inputs.ActorRotation = FRotator(0.f, ActorYaw, 0.f);
		Inputs.AimRotation = Inputs.ActorRotation;
		Inputs.bOnGround = true;
		return Inputs;
	}

	FLocomotionAnimState Compute(const FLocomotionAnimInputs& Inputs, const FLocomotionAnimState& Previous)
	{
		FLocomotionAnimSettings Settings;
		Settings.MovingSpeed = 10.f;
		Settings.DirectionHysteresis = 15.f;
		Settings.AimAlphaDegrees = 90.f;
		return LocomotionAnimState::Compute(Inputs, Previous, Settings);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAnimDirectionTest, "TypicalShooter.Locomotion.Anim.Direction", ShootingTest::Flags)
bool FLocomotionAnimDirectionTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionAnimTest;
	const FLocomotionAnimState None;

	const FLocomotionAnimState Forward = LocomotionAnimTest::Compute(MakeInputs(FVector(300.f, 0.f, 0.f)), None);
	TestEqual(TEXT("Ground speed"), Forward.GroundSpeed, 300.f);
	TestEqual(TEXT("Forward angle"), Forward.DirectionAngle, 0.f);
	TestEqual(TEXT("Forward direction"), Forward.Direction, ELocomotionDirection::Forward);
	TestTrue(TEXT("Moving"), Forward.bIsMoving);

	const FLocomotionAnimState Right = LocomotionAnimTest::Compute(MakeInputs(FVector(0.f, 300.f, 0.f)), None);
	TestEqual(TEXT("Right angle"), Right.DirectionAngle, 90.f, 0.01f);
	TestEqual(TEXT("Right direction"), Right.Direction, ELocomotionDirection::Right);

	const FLocomotionAnimState Back = LocomotionAnimTest::Compute(MakeInputs(FVector(-300.f, 0.f, 0.f)), None);
	TestEqual(TEXT("Backward direction"), Back.Direction, ELocomotionDirection::Backward);

	const FLocomotionAnimState Turned = LocomotionAnimTest::Compute(MakeInputs(FVector(300.f, 0.f, 0.f), 90.f), None);
	TestEqual(TEXT("Angle is relative to the body"), Turned.DirectionAngle, -90.f, 0.01f);
	TestEqual(TEXT("Body facing +Y moving +X goes left"), Turned.Direction, ELocomotionDirection::Left);

	// Hysteresis: near a border the previous direction is kept.
	const FVector Diagonal = FRotator(0.f, 50.f, 0.f).Vector() * 300.f;
	FLocomotionAnimState Previous;
	Previous.Direction = ELocomotionDirection::Forward;
	TestEqual(TEXT("Forward kept at 50 degrees"), LocomotionAnimTest::Compute(MakeInputs(Diagonal), Previous).Direction,
		ELocomotionDirection::Forward);
	Previous.Direction = ELocomotionDirection::Right;
	TestEqual(TEXT("Right kept at 50 degrees"), LocomotionAnimTest::Compute(MakeInputs(Diagonal), Previous).Direction,
		ELocomotionDirection::Right);

	const FLocomotionAnimState Standing = LocomotionAnimTest::Compute(MakeInputs(FVector::ZeroVector), Right);
	TestFalse(TEXT("Not moving"), Standing.bIsMoving);
	TestEqual(TEXT("Standing keeps the last direction"), Standing.Direction, ELocomotionDirection::Right);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAnimAimTest, "TypicalShooter.Locomotion.Anim.AimAndAir", ShootingTest::Flags)
bool FLocomotionAnimAimTest::RunTest(const FString& Parameters)
{
	FLocomotionAnimInputs Inputs = LocomotionAnimTest::MakeInputs(FVector(0.f, 0.f, -500.f), 170.f);
	Inputs.AimRotation = FRotator(30.f, -170.f, 0.f);
	Inputs.bOnGround = false;

	const FLocomotionAnimState State = LocomotionAnimTest::Compute(Inputs, FLocomotionAnimState());
	TestEqual(TEXT("Aim pitch"), State.AimPitch, 30.f, 0.01f);
	TestEqual(TEXT("Aim yaw relative to the body, wrapped"), State.AimYaw, 20.f, 0.01f);
	TestFalse(TEXT("In the air"), State.bOnGround);
	TestEqual(TEXT("Vertical speed"), State.VerticalSpeed, -500.f);
	TestEqual(TEXT("Falling does not count as ground speed"), State.GroundSpeed, 0.f);
	return true;
}

// Aim offset assets of the template (AO_Rifle) take -1..1 per axis, not degrees: 90 degrees = 1, beyond is clamped.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAnimAimAlphaTest, "TypicalShooter.Locomotion.Anim.AimAlpha", ShootingTest::Flags)
bool FLocomotionAnimAimAlphaTest::RunTest(const FString& Parameters)
{
	FLocomotionAnimInputs Inputs = LocomotionAnimTest::MakeInputs(FVector::ZeroVector, 0.f);
	Inputs.AimRotation = FRotator(-45.f, 30.f, 0.f);
	const FLocomotionAnimState Level = LocomotionAnimTest::Compute(Inputs, FLocomotionAnimState());
	TestEqual(TEXT("Pitch 45 down = -0.5"), Level.AimPitchAlpha, -0.5f, 0.001f);
	TestEqual(TEXT("Yaw 30 right = 1/3"), Level.AimYawAlpha, 1.f / 3.f, 0.001f);

	Inputs.AimRotation = FRotator(355.f, 0.f, 0.f); // unnormalized: 5 degrees down
	const FLocomotionAnimState SlightlyDown = LocomotionAnimTest::Compute(Inputs, FLocomotionAnimState());
	TestEqual(TEXT("Small pitch stays small"), SlightlyDown.AimPitchAlpha, -5.f / 90.f, 0.001f);

	Inputs.AimRotation = FRotator(0.f, 150.f, 0.f);
	TestEqual(TEXT("Yaw beyond 90 is clamped"), LocomotionAnimTest::Compute(Inputs, FLocomotionAnimState()).AimYawAlpha, 1.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAnimGatherTest, "TypicalShooter.Locomotion.Anim.Gather", ShootingTest::Flags)
bool FLocomotionAnimGatherTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const LocomotionTest::FRunner R(F);
	R.Movement()->SetStateRequested(MovementTags::Movement_State_Sprinting, true);
	R.Run(0.f, 0.5f);

	const FLocomotionAnimInputs Inputs = LocomotionAnimState::Gather(*R.Character);
	TestTrue(TEXT("Velocity from the movement"), Inputs.Velocity.X > 500.f);
	TestTrue(TEXT("On the ground"), Inputs.bOnGround);
	TestTrue(TEXT("Accelerating"), Inputs.bHasAcceleration);
	TestTrue(TEXT("Active movement states"), Inputs.MovementStates.HasTagExact(MovementTags::Movement_State_Sprinting));

	R.Movement()->DisableMovement();
	TestTrue(TEXT("The dead who cannot move are not in the air"), LocomotionAnimState::Gather(*R.Character).bOnGround);
	return true;
}

#endif

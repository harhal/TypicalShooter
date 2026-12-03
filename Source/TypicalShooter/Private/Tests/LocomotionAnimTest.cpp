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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAnimDirectionTest, "TypicalShooter.Locomotion.Anim.Direction", ShootingTest::Flags)
bool FLocomotionAnimDirectionTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionAnimTest;
	const FLocomotionAnimState None;

	const FLocomotionAnimState Forward = LocomotionAnimState::Compute(MakeInputs(FVector(300.f, 0.f, 0.f)), None);
	TestEqual(TEXT("Ground speed"), Forward.GroundSpeed, 300.f);
	TestEqual(TEXT("Forward angle"), Forward.DirectionAngle, 0.f);
	TestEqual(TEXT("Forward direction"), Forward.Direction, ELocomotionDirection::Forward);
	TestTrue(TEXT("Moving"), Forward.bIsMoving);

	const FLocomotionAnimState Right = LocomotionAnimState::Compute(MakeInputs(FVector(0.f, 300.f, 0.f)), None);
	TestEqual(TEXT("Right angle"), Right.DirectionAngle, 90.f, 0.01f);
	TestEqual(TEXT("Right direction"), Right.Direction, ELocomotionDirection::Right);

	const FLocomotionAnimState Back = LocomotionAnimState::Compute(MakeInputs(FVector(-300.f, 0.f, 0.f)), None);
	TestEqual(TEXT("Backward direction"), Back.Direction, ELocomotionDirection::Backward);

	const FLocomotionAnimState Turned = LocomotionAnimState::Compute(MakeInputs(FVector(300.f, 0.f, 0.f), 90.f), None);
	TestEqual(TEXT("Angle is relative to the body"), Turned.DirectionAngle, -90.f, 0.01f);
	TestEqual(TEXT("Body facing +Y moving +X goes left"), Turned.Direction, ELocomotionDirection::Left);

	// Hysteresis: near a border the previous direction is kept.
	const FVector Diagonal = FRotator(0.f, 50.f, 0.f).Vector() * 300.f;
	FLocomotionAnimState Previous;
	Previous.Direction = ELocomotionDirection::Forward;
	TestEqual(TEXT("Forward kept at 50 degrees"), LocomotionAnimState::Compute(MakeInputs(Diagonal), Previous).Direction,
		ELocomotionDirection::Forward);
	Previous.Direction = ELocomotionDirection::Right;
	TestEqual(TEXT("Right kept at 50 degrees"), LocomotionAnimState::Compute(MakeInputs(Diagonal), Previous).Direction,
		ELocomotionDirection::Right);

	const FLocomotionAnimState Standing = LocomotionAnimState::Compute(MakeInputs(FVector::ZeroVector), Right);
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

	const FLocomotionAnimState State = LocomotionAnimState::Compute(Inputs, FLocomotionAnimState());
	TestEqual(TEXT("Aim pitch"), State.AimPitch, 30.f, 0.01f);
	TestEqual(TEXT("Aim yaw relative to the body, wrapped"), State.AimYaw, 20.f, 0.01f);
	TestFalse(TEXT("In the air"), State.bOnGround);
	TestEqual(TEXT("Vertical speed"), State.VerticalSpeed, -500.f);
	TestEqual(TEXT("Falling does not count as ground speed"), State.GroundSpeed, 0.f);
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
	return true;
}

#endif

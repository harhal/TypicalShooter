#include "Animation/LocomotionAnimState.h"

#include "GameFramework/Character.h"
#include "Movement/TSCharacterMovementComponent.h"

namespace LocomotionAnimStatePrivate
{
	/** A right angle: the directions lie a quarter turn apart. */
	constexpr float QuarterTurn = 180.f / 2.f;

	float GetAngle(const ELocomotionDirection Direction)
	{
		switch (Direction)
		{
		case ELocomotionDirection::Forward:  return 0.f;
		case ELocomotionDirection::Right:    return QuarterTurn;
		case ELocomotionDirection::Left:     return -QuarterTurn;
		case ELocomotionDirection::Backward: return 2.f * QuarterTurn;
		}
		return 0.f;
	}

	/** Whether Angle lies in Direction's sector widened by Margin on each border (Margin 0 = plain quarter turn sectors). */
	bool IsInDirection(const float Angle, const ELocomotionDirection Direction, const float Margin)
	{
		return FMath::Abs(FMath::FindDeltaAngleDegrees(GetAngle(Direction), Angle)) <= QuarterTurn / 2.f + Margin;
	}

	ELocomotionDirection SelectDirection(const float Angle, const ELocomotionDirection Previous, const float Hysteresis)
	{
		if (IsInDirection(Angle, Previous, Hysteresis))
		{
			return Previous;
		}
		for (const ELocomotionDirection Candidate : { ELocomotionDirection::Forward, ELocomotionDirection::Right,
			ELocomotionDirection::Left, ELocomotionDirection::Backward })
		{
			if (IsInDirection(Angle, Candidate, 0.f))
			{
				return Candidate;
			}
		}
		return ELocomotionDirection::Backward;
	}
}

FLocomotionAnimInputs LocomotionAnimState::Gather(const ACharacter& Character)
{
	FLocomotionAnimInputs Inputs;
	Inputs.Velocity = Character.GetVelocity();
	Inputs.ActorRotation = Character.GetActorRotation();
	Inputs.AimRotation = Character.GetBaseAimRotation();
	if (const UCharacterMovementComponent* Movement = Character.GetCharacterMovement())
	{
		// Who does not move at all (the dead) stands where it is, it does not fly.
		Inputs.bOnGround = Movement->IsMovingOnGround() || Movement->MovementMode == MOVE_None;
		Inputs.bHasAcceleration = !Movement->GetCurrentAcceleration().IsNearlyZero();
	}
	if (const UTSCharacterMovementComponent* TSMovement = Cast<UTSCharacterMovementComponent>(Character.GetCharacterMovement()))
	{
		Inputs.MovementStates = TSMovement->GetActiveStates();
	}
	return Inputs;
}

FLocomotionAnimState LocomotionAnimState::Compute(const FLocomotionAnimInputs& Inputs, const FLocomotionAnimState& Previous,
	const FLocomotionAnimSettings& Settings)
{
	FLocomotionAnimState State;
	const float HorizontalSpeed = Inputs.Velocity.Size2D();
	State.GroundSpeed = Inputs.bOnGround ? HorizontalSpeed : 0.f;
	State.VerticalSpeed = Inputs.Velocity.Z;
	State.bIsMoving = State.GroundSpeed > Settings.MovingSpeed;
	State.bHasAcceleration = Inputs.bHasAcceleration;
	State.bOnGround = Inputs.bOnGround;
	State.MovementStates = Inputs.MovementStates;

	State.Direction = Previous.Direction;
	State.DirectionAngle = Previous.DirectionAngle;
	if (HorizontalSpeed > Settings.MovingSpeed)
	{
		State.DirectionAngle = FRotator::NormalizeAxis(Inputs.Velocity.Rotation().Yaw - Inputs.ActorRotation.Yaw);
		State.Direction = LocomotionAnimStatePrivate::SelectDirection(State.DirectionAngle, Previous.Direction, Settings.DirectionHysteresis);
	}

	State.AimPitch = FRotator::NormalizeAxis(Inputs.AimRotation.Pitch);
	State.AimYaw = FRotator::NormalizeAxis(Inputs.AimRotation.Yaw - Inputs.ActorRotation.Yaw);
	State.AimPitchAlpha = FMath::Clamp(State.AimPitch / Settings.AimAlphaDegrees, -1.f, 1.f);
	State.AimYawAlpha = FMath::Clamp(State.AimYaw / Settings.AimAlphaDegrees, -1.f, 1.f);
	return State;
}

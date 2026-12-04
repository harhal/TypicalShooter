#include "Animation/LocomotionAnimState.h"

#include "GameFramework/Character.h"
#include "Movement/TSCharacterMovementComponent.h"

namespace LocomotionAnimStatePrivate
{
	/** Whether Angle lies in Direction's sector widened by Margin on each border (Margin 0 = plain 90-degree sectors). */
	bool IsInDirection(const float Angle, const ELocomotionDirection Direction, const float Margin)
	{
		switch (Direction)
		{
		case ELocomotionDirection::Forward:  return FMath::Abs(Angle) <= 45.f + Margin;
		case ELocomotionDirection::Backward: return FMath::Abs(Angle) >= 135.f - Margin;
		case ELocomotionDirection::Right:    return Angle > 45.f - Margin && Angle < 135.f + Margin;
		case ELocomotionDirection::Left:     return Angle < -45.f + Margin && Angle > -135.f - Margin;
		}
		return false;
	}

	ELocomotionDirection SelectDirection(const float Angle, const ELocomotionDirection Previous)
	{
		if (IsInDirection(Angle, Previous, LocomotionAnimState::DirectionHysteresis))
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
		Inputs.bOnGround = Movement->IsMovingOnGround();
		Inputs.bHasAcceleration = !Movement->GetCurrentAcceleration().IsNearlyZero();
	}
	if (const UTSCharacterMovementComponent* TSMovement = Cast<UTSCharacterMovementComponent>(Character.GetCharacterMovement()))
	{
		Inputs.MovementStates = TSMovement->GetActiveStates();
	}
	return Inputs;
}

FLocomotionAnimState LocomotionAnimState::Compute(const FLocomotionAnimInputs& Inputs, const FLocomotionAnimState& Previous)
{
	FLocomotionAnimState State;
	const float HorizontalSpeed = Inputs.Velocity.Size2D();
	State.GroundSpeed = Inputs.bOnGround ? HorizontalSpeed : 0.f;
	State.VerticalSpeed = Inputs.Velocity.Z;
	State.bIsMoving = State.GroundSpeed > MovingSpeed;
	State.bHasAcceleration = Inputs.bHasAcceleration;
	State.bOnGround = Inputs.bOnGround;
	State.MovementStates = Inputs.MovementStates;

	State.Direction = Previous.Direction;
	State.DirectionAngle = Previous.DirectionAngle;
	if (HorizontalSpeed > MovingSpeed)
	{
		State.DirectionAngle = FRotator::NormalizeAxis(Inputs.Velocity.Rotation().Yaw - Inputs.ActorRotation.Yaw);
		State.Direction = LocomotionAnimStatePrivate::SelectDirection(State.DirectionAngle, Previous.Direction);
	}

	State.AimPitch = FRotator::NormalizeAxis(Inputs.AimRotation.Pitch);
	State.AimYaw = FRotator::NormalizeAxis(Inputs.AimRotation.Yaw - Inputs.ActorRotation.Yaw);
	State.AimPitchAlpha = FMath::Clamp(State.AimPitch / AimAlphaDegrees, -1.f, 1.f);
	State.AimYawAlpha = FMath::Clamp(State.AimYaw / AimAlphaDegrees, -1.f, 1.f);
	return State;
}

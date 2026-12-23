#include "Animation/FirstPersonArmsMotion.h"

#include "Movement/MovementTags.h"

namespace FirstPersonArmsMotionPrivate
{
	/** Bob phase advances one full cycle per BobStride of ground distance; vertical bob runs at twice the rate. */
	FVector Bob(FFirstPersonArmsPose& Pose, const FLocomotionAnimState& State, const float DeltaTime, const FFirstPersonArmsSettings& Settings)
	{
		const float TargetScale = FMath::Clamp(State.GroundSpeed / Settings.ReferenceSpeed, 0.f, Settings.MaxBobScale);
		Pose.BobScale = FMath::FInterpTo(Pose.BobScale, TargetScale, DeltaTime, Settings.BobBlendSpeed);
		Pose.BobPhase = FMath::Fmod(Pose.BobPhase + State.GroundSpeed / Settings.BobStride * UE_TWO_PI * DeltaTime, UE_TWO_PI);
		return FVector(0.f,
			FMath::Sin(Pose.BobPhase) * Settings.BobAmplitude.Y,
			FMath::Sin(2.f * Pose.BobPhase) * Settings.BobAmplitude.Z) * Pose.BobScale;
	}

	/** Sway lags behind the look rate, bounded, and settles back when the look stops. */
	void Sway(FFirstPersonArmsPose& Pose, const FRotator& LookDelta, const float DeltaTime, const FFirstPersonArmsSettings& Settings)
	{
		const float InvDelta = DeltaTime > UE_KINDA_SMALL_NUMBER ? 1.f / DeltaTime : 0.f;
		const auto Target = [&](const double Delta)
		{
			return FMath::Clamp(-static_cast<float>(Delta) * InvDelta * Settings.SwayPerLookRate, -Settings.SwayMax, Settings.SwayMax);
		};
		const FRotator TargetSway(Target(LookDelta.Pitch), Target(LookDelta.Yaw), 0.f);
		Pose.Sway = FMath::RInterpTo(Pose.Sway, TargetSway, DeltaTime, Settings.SwayBlendSpeed);
	}
}

FFirstPersonArmsPose FirstPersonArmsMotion::Step(const FFirstPersonArmsPose& Previous, const FLocomotionAnimState& State,
	const FRotator& LookDelta, const float DeltaTime, const FFirstPersonArmsSettings& Settings)
{
	using namespace FirstPersonArmsMotionPrivate;
	FFirstPersonArmsPose Pose = Previous;
	const FVector BobOffset = Bob(Pose, State, DeltaTime, Settings);
	Sway(Pose, LookDelta, DeltaTime, Settings);

	const bool bSprinting = State.MovementStates.HasTagExact(MovementTags::Movement_State_Sprinting);
	Pose.SprintAlpha = FMath::FInterpTo(Pose.SprintAlpha, bSprinting ? 1.f : 0.f, DeltaTime, Settings.SprintBlendSpeed);

	Pose.Offset = BobOffset + Settings.SprintOffset * Pose.SprintAlpha;
	Pose.Rotation = Pose.Sway + Settings.SprintRotation * Pose.SprintAlpha;
	return Pose;
}

#include "Animation/FirstPersonAimCorrection.h"

float FirstPersonAimCorrection::Step(const float Correction, const float LookPitch, const float BarrelPitch, const float DeltaTime,
	const float Speed, const float MaxCorrection)
{
	const float Error = FRotator::NormalizeAxis(LookPitch - BarrelPitch);
	const float Alpha = FMath::Min(1.f, DeltaTime * Speed);
	return FMath::Clamp(Correction + Error * Alpha, -MaxCorrection, MaxCorrection);
}

FQuat FirstPersonAimCorrection::ToComponentSpace(const FRotator& ViewRotation, const FQuat& ComponentRotation, const float Angle)
{
	const FQuat View = ViewRotation.Quaternion();
	const FQuat WorldDelta = View * FRotator(Angle, 0.f, 0.f).Quaternion() * View.Inverse();
	return ComponentRotation.Inverse() * WorldDelta * ComponentRotation;
}

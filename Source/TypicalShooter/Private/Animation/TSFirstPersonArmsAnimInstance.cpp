#include "Animation/TSFirstPersonArmsAnimInstance.h"

void UTSFirstPersonArmsAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	const FRotator LookDelta = LastAim.IsSet() ? (Inputs.AimRotation - LastAim.GetValue()).GetNormalized() : FRotator::ZeroRotator;
	LastAim = Inputs.AimRotation;
	ArmsPose = FirstPersonArmsMotion::Step(ArmsPose, Locomotion, LookDelta, DeltaSeconds, ArmsSettings);
}

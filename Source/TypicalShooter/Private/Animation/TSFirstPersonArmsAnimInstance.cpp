#include "Animation/TSFirstPersonArmsAnimInstance.h"

#include "Animation/FirstPersonAimCorrection.h"
#include "Components/SkeletalMeshComponent.h"

void UTSFirstPersonArmsAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	UpdateAimCorrection(DeltaSeconds);
}

void UTSFirstPersonArmsAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	const FRotator LookDelta = LastAim.IsSet() ? (Inputs.AimRotation - LastAim.GetValue()).GetNormalized() : FRotator::ZeroRotator;
	LastAim = Inputs.AimRotation;
	ArmsPose = FirstPersonArmsMotion::Step(ArmsPose, Locomotion, LookDelta, DeltaSeconds, ArmsSettings);
	ArmsPose.Rotation = (AimCorrectionRotation * ArmsPose.Rotation.Quaternion()).Rotator();
}

void UTSFirstPersonArmsAnimInstance::UpdateAimCorrection(const float DeltaSeconds)
{
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const USceneComponent* Weapon = FindAimedWeapon();
	if (!Mesh || !Weapon)
	{
		AimCorrection = 0.f;
		AimCorrectionRotation = FQuat::Identity;
		return;
	}
	// The barrel seen now carries the previous correction; the step removes what is left of the error.
	const float BarrelPitch = Weapon->GetSocketRotation(AimSocket).Pitch;
	AimCorrection = FirstPersonAimCorrection::Step(AimCorrection, Inputs.AimRotation.Pitch, BarrelPitch, DeltaSeconds,
		AimCorrectionSpeed, MaxAimCorrection);
	AimCorrectionRotation = FirstPersonAimCorrection::ToComponentSpace(Inputs.AimRotation, Mesh->GetComponentQuat(), AimCorrection);
}

const USceneComponent* UTSFirstPersonArmsAnimInstance::FindAimedWeapon()
{
	if (AimedWeapon.IsValid() || AimSocket.IsNone())
	{
		return AimedWeapon.Get();
	}
	if (const USkeletalMeshComponent* Mesh = GetSkelMeshComponent())
	{
		for (const USceneComponent* Child : Mesh->GetAttachChildren())
		{
			if (Child && Child->DoesSocketExist(AimSocket))
			{
				AimedWeapon = Child;
				break;
			}
		}
	}
	return AimedWeapon.Get();
}

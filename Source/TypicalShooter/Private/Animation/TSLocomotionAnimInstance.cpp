#include "Animation/TSLocomotionAnimInstance.h"

#include "Animation/FirstPersonWeaponAim.h"
#include "Animation/WeaponGripIK.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMeshSocket.h"
#include "GameFramework/Character.h"

void UTSLocomotionAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (const ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner()))
	{
		Inputs = LocomotionAnimState::Gather(*Character);
	}
	LeftHandGripAlpha = UpdateLeftHandGrip() ? 1.f : 0.f;
}

void UTSLocomotionAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	Locomotion = LocomotionAnimState::Compute(Inputs, Locomotion, LocomotionSettings);
}

bool UTSLocomotionAnimInstance::UpdateLeftHandGrip()
{
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!Mesh || WeaponLeftGripSocket.IsNone())
	{
		return false;
	}
	if (!GripWeapon.IsValid() || GripWeapon->GetAttachParent() != Mesh)
	{
		GripWeapon = FirstPersonWeaponAim::FindHeldWeapon(*Mesh, WeaponLeftGripSocket);
	}
	const USkeletalMeshSocket* Palm = Mesh->GetSocketByName(LeftPalmSocket);
	const int32 RightHand = Mesh->GetBoneIndex(GripRightHandBone);
	const int32 LeftHand = Mesh->GetBoneIndex(GripLeftHandBone);
	if (!GripWeapon.IsValid() || !Palm || Palm->BoneName != GripLeftHandBone || RightHand == INDEX_NONE || LeftHand == INDEX_NONE)
	{
		return false;
	}
	LeftHandGripEffector = WeaponGripIK::LeftHandEffector(Mesh->GetBoneTransform(RightHand), Mesh->GetBoneTransform(LeftHand),
		Palm->RelativeLocation, GripWeapon->GetSocketLocation(WeaponLeftGripSocket));
	return true;
}

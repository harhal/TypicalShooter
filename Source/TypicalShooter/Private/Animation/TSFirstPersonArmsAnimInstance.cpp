#include "Animation/TSFirstPersonArmsAnimInstance.h"

#include "Animation/FirstPersonWeaponAim.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Shooting/ShotAim.h"

void UTSFirstPersonArmsAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	bWeaponAim = UpdateWeaponAim();
}

void UTSFirstPersonArmsAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	const FRotator LookDelta = LastAim.IsSet() ? (Inputs.AimRotation - LastAim.GetValue()).GetNormalized() : FRotator::ZeroRotator;
	LastAim = Inputs.AimRotation;
	ArmsPose = FirstPersonArmsMotion::Step(ArmsPose, Locomotion, LookDelta, DeltaSeconds, ArmsSettings);

	// The ABP adds ArmsPose.Rotation to the clavicles in component space; the hands keep it on top of the aim.
	WeaponAimAlpha = bWeaponAim ? 1.f - ArmsPose.SprintAlpha : 0.f;
	const FQuat RightHand = ArmsPose.Rotation.Quaternion() * AimHandRotation;
	RightHandAimRotation = RightHand.Rotator();
	LeftHandAimRotation = (RightHand * LeftInRightRotation).Rotator();
}

bool UTSFirstPersonArmsAnimInstance::UpdateWeaponAim()
{
	const ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner());
	const USkeletalMeshComponent* Arms = GetSkelMeshComponent();
	const USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	const USceneComponent* Weapon = FindHeldWeapon();
	if (!Character || !Character->IsLocallyControlled() || !Arms || !Body || Body == Arms || !Weapon)
	{
		return false;
	}
	const int32 BodyRight = Body->GetBoneIndex(RightHandBone);
	const int32 BodyLeft = Body->GetBoneIndex(LeftHandBone);
	if (BodyRight == INDEX_NONE || BodyLeft == INDEX_NONE || Arms->GetBoneIndex(RightHandBone) == INDEX_NONE)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Character->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	const FShotAim Aim = FShotAim::Compute(*Character, AimRange);
	const FVector Target = FirstPersonWeaponAim::AimTarget(ViewLocation, Aim.ViewDirection, Aim.AimPoint, MinAimDistance);

	// Barrel and hand of the last evaluated pose: their relative rotation is the weapon's grip, whatever the hand does.
	const FTransform Barrel = Weapon->GetSocketTransform(BarrelSocket);
	const FQuat BarrelInHand = Arms->GetBoneQuaternion(RightHandBone).Inverse() * Barrel.GetRotation();
	const FQuat Hand = FirstPersonWeaponAim::HandRotation(Barrel.GetLocation(), Target, ViewRotation.Quaternion().GetUpVector(),
		BarrelInHand);
	AimHandRotation = Arms->GetComponentQuat().Inverse() * Hand;

	// The left hand keeps the grip the (unmodified) body animation holds relative to the right hand.
	const FTransform LeftInRight = Body->GetBoneTransform(BodyLeft).GetRelativeTransform(Body->GetBoneTransform(BodyRight));
	LeftHandInRightHand = LeftInRight.GetLocation();
	LeftInRightRotation = LeftInRight.GetRotation();
	return true;
}

const USceneComponent* UTSFirstPersonArmsAnimInstance::FindHeldWeapon()
{
	if (HeldWeapon.IsValid() || BarrelSocket.IsNone())
	{
		return HeldWeapon.Get();
	}
	if (const USkeletalMeshComponent* Mesh = GetSkelMeshComponent())
	{
		for (const USceneComponent* Child : Mesh->GetAttachChildren())
		{
			if (Child && Child->DoesSocketExist(BarrelSocket))
			{
				HeldWeapon = Child;
				break;
			}
		}
	}
	return HeldWeapon.Get();
}

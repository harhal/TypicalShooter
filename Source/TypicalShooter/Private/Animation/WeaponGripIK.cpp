#include "Animation/WeaponGripIK.h"

FVector WeaponGripIK::LeftHandEffector(const FTransform& RightHand, const FTransform& LeftHand, const FVector& PalmInLeftHand,
	const FVector& WeaponGrip)
{
	const FVector LeftHandTarget = WeaponGrip - LeftHand.TransformVector(PalmInLeftHand);
	return RightHand.InverseTransformPosition(LeftHandTarget);
}

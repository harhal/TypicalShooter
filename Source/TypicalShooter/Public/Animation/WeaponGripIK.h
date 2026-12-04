// Left hand on the held weapon's fore grip (Docs/Features/Locomotion.md, R11): the rifle animations hold the weapon
// attached to the right hand, the left hand only roughly where the weapon is. The ABP pulls the left hand with two bone
// IK so that its palm lands on the weapon's left hand grip socket. Pure math.

#pragma once

#include "CoreMinimal.h"

namespace WeaponGripIK
{
	/** Two bone IK effector of the left hand bone, in the right hand bone's space, that puts the palm (PalmInLeftHand,
	 * offset from the left hand bone in its own space) on WeaponGrip. Transforms in one space (world or component);
	 * the left hand keeps its rotation. */
	TYPICALSHOOTER_API FVector LeftHandEffector(const FTransform& RightHand, const FTransform& LeftHand,
		const FVector& PalmInLeftHand, const FVector& WeaponGrip);
}

// A bone of an enemy's skinned body as a place for something authored relative to the capsule: a glowing part, a weak spot.

#pragma once

#include "CoreMinimal.h"

class AActor;
class USkeletalMeshComponent;

namespace EnemyBodyBone
{
	/** The owner's body mesh when it has Bone (else null), with the bone relative to the capsule in the reference pose: what
	 *  is placed by it sits where authored whatever the body plays at the moment. */
	USkeletalMeshComponent* Find(const AActor& Owner, FName Bone, FTransform& OutBoneOnCapsule);
}

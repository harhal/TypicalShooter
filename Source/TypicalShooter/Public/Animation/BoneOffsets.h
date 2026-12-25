// Turns single bones of a finished pose: a procedural motion (a rocking chair, a recoil) on top of whatever clip plays.

#pragma once

#include "CoreMinimal.h"

struct FCompactPose;

struct FBoneOffset
{
	FName Bone;

	/** In the mesh component's space, about the bone itself; its children go along. */
	FQuat Rotation = FQuat::Identity;
};

namespace BoneOffsets
{
	/** In the given order: parents first. A bone the pose does not have is skipped. */
	void Apply(FCompactPose& Pose, TConstArrayView<FBoneOffset> Offsets);
}

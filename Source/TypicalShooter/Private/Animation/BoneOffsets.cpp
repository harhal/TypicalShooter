#include "Animation/BoneOffsets.h"

#include "BoneContainer.h"
#include "BonePose.h"

namespace
{
	FQuat GetComponentRotation(const FCompactPose& Pose, FCompactPoseBoneIndex Bone)
	{
		FQuat Rotation = FQuat::Identity;
		for (; Bone.IsValid(); Bone = Pose.GetParentBoneIndex(Bone))
		{
			Rotation = Pose[Bone].GetRotation() * Rotation;
		}
		return Rotation;
	}
}

void BoneOffsets::Apply(FCompactPose& Pose, const TConstArrayView<FBoneOffset> Offsets)
{
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	for (const FBoneOffset& Offset : Offsets)
	{
		const int32 MeshBone = Bones.GetPoseBoneIndexForBoneName(Offset.Bone);
		const FCompactPoseBoneIndex Bone = MeshBone != INDEX_NONE
			? Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshBone)) : FCompactPoseBoneIndex(INDEX_NONE);
		if (Bone.IsValid())
		{
			const FQuat Parent = GetComponentRotation(Pose, Pose.GetParentBoneIndex(Bone));
			Pose[Bone].SetRotation((Parent.Inverse() * Offset.Rotation * Parent * Pose[Bone].GetRotation()).GetNormalized());
		}
	}
}

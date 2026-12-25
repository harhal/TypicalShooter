#include "Enemies/EnemyBodyBone.h"

#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

USkeletalMeshComponent* EnemyBodyBone::Find(const AActor& Owner, const FName Bone, FTransform& OutBoneOnCapsule)
{
	const ACharacter* Character = Cast<ACharacter>(&Owner);
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	const USkinnedAsset* Asset = Body ? Body->GetSkinnedAsset() : nullptr;
	const int32 Index = Asset && !Bone.IsNone() ? Asset->GetRefSkeleton().FindBoneIndex(Bone) : INDEX_NONE;
	if (Index == INDEX_NONE || Body->GetAttachParent() != Owner.GetRootComponent())
	{
		return nullptr;
	}
	OutBoneOnCapsule = FAnimationRuntime::GetComponentSpaceTransformRefPose(Asset->GetRefSkeleton(), Index) * Body->GetRelativeTransform();
	return Body;
}

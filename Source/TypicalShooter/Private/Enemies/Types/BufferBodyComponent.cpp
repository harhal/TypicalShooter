#include "Enemies/Types/BufferBodyComponent.h"

#include "Animation/AnimSequenceBase.h"
#include "Animation/ClipBlendAnimInstance.h"
#include "Animation/DeathRagdoll.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"

UBufferBodyComponent::UBufferBodyComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UBufferBodyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBufferBodyComponent, Reaction);
}

void UBufferBodyComponent::BeginPlay()
{
	Super::BeginPlay();
	Telegraph = GetOwner()->FindComponentByClass<UEnemyTelegraphComponent>();
	GatherParts();
	UpdateLinkParts();
	UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>();
	if (Receiver && GetOwner()->HasAuthority())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &UBufferBodyComponent::HandleDamage);
	}
}

void UBufferBodyComponent::GatherParts()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh)
	{
		return;
	}
	Mesh->AddTickPrerequisiteComponent(this); // the pose of this frame takes this frame's clip and lean
	TInlineComponentArray<USkeletalMeshComponent*> Parts(GetOwner());
	for (USkeletalMeshComponent* Part : Parts)
	{
		if (Part != Mesh)
		{
			Part->SetLeaderPoseComponent(Mesh);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if (Part->ComponentHasTag(LinkPartsTag))
			{
				LinkParts.Add(Part);
			}
		}
	}
}

bool UBufferBodyComponent::IsLinked() const
{
	return Telegraph && Telegraph->GetKind() == EEnemyTelegraphKind::Link;
}

void UBufferBodyComponent::UpdateLinkParts() const
{
	for (USkeletalMeshComponent* Part : LinkParts)
	{
		Part->SetVisibility(IsLinked());
	}
}

void UBufferBodyComponent::Animate()
{
	UClipBlendAnimInstance* Anim = Mesh ? Cast<UClipBlendAnimInstance>(Mesh->GetAnimInstance()) : nullptr;
	if (!Anim)
	{
		return;
	}
	FBufferBodyAnimation::FInput Input;
	Input.Reaction = Reaction;
	Input.bLinked = IsLinked();
	Input.bFlying = GetOwner()->GetVelocity().Size2D() >= FlySpeed;
	Input.bFinished = Anim->GetBlend().IsFinished();
	const EBufferBodyClip Clip = Animation.Update(Input);
	Anim->PlayClip(Clips.Get(Clip), FBufferBodyAnimation::IsLooped(Clip), 1.f, BlendTime);
	Anim->SetBoneOffsets(GetBoneOffsets());
}

TArray<FBoneOffset> UBufferBodyComponent::GetBoneOffsets() const
{
	// The lean is in the enemy's space, the pose in the mesh's.
	const FQuat MeshToOwner = Mesh->GetRelativeRotation().Quaternion();
	const auto ToMesh = [&MeshToOwner](const FVector2D& Tilt)
	{
		return MeshToOwner.Inverse() * FBufferChairSpring::ToRotation(Tilt) * MeshToOwner;
	};
	TArray<FBoneOffset> Offsets = {{ChairBone, ToMesh(Chair.GetTilt())}};
	for (const FName Bone : FollowerBones)
	{
		Offsets.Add({Bone, ToMesh(Chair.GetFollowerLag())});
	}
	return Offsets;
}

void UBufferBodyComponent::SetReaction(const EBufferBodyReaction NewReaction)
{
	if (NewReaction != Reaction)
	{
		Reaction = NewReaction;
		GetOwner()->ForceNetUpdate();
	}
}

void UBufferBodyComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const FVector Direction = DeathRagdoll::PushDirection(Hit);
	if (!Direction.IsZero())
	{
		MulticastPushChair(Direction, Damage.GetTotal());
	}
}

void UBufferBodyComponent::MulticastPushChair_Implementation(const FVector_NetQuantizeNormal Direction, const float Damage)
{
	Chair.Push(GetOwner()->GetActorRotation().UnrotateVector(Direction), Damage, Rocking);
}

void UBufferBodyComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Chair.Step(DeltaTime, Rocking);
	UpdateLinkParts();
	Animate();
}

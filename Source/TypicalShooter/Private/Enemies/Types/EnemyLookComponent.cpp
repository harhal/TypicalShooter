#include "Enemies/Types/EnemyLookComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyBodyBone.h"
#include "Enemies/Types/EnemyShape.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"

void UEnemyLookComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer || !GetOwner()->GetRootComponent())
	{
		return;
	}
	for (int32 Index = 0; Index < Look.Parts.Num(); ++Index)
	{
		PartMeshes.Add(BuildPart(Look.Parts[Index]));
		PartMaterials.Add(EnemyShape::CreateMaterial(*PartMeshes.Last()));
		ApplyPart(Index);
	}
	UMaterialInterface* Material = EnemyShape::LoadMaterial();
	if (bTintBodyMesh && Material)
	{
		TintBodyMesh(*Material);
	}
}

void UEnemyLookComponent::TintBodyMesh(UMaterialInterface& Material)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh || !Mesh->GetSkinnedAsset())
	{
		return;
	}
	UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(&Material, this);
	EnemyShape::Paint(Tint, Look.Body, 0.f);
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		Mesh->SetMaterial(Slot, Tint);
	}
}

void UEnemyLookComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UStaticMeshComponent* Mesh : PartMeshes)
	{
		if (Mesh)
		{
			Mesh->DestroyComponent();
		}
	}
	PartMeshes.Reset();
	PartMaterials.Reset();
	Super::EndPlay(EndPlayReason);
}

UStaticMeshComponent* UEnemyLookComponent::BuildPart(const FEnemyLookPart& Part)
{
	UStaticMeshComponent* Mesh = EnemyShape::Make(*GetOwner(), Part.Shape, GetOwner()->GetRootComponent());
	const FTransform OnCapsule(Part.Rotation, Part.Location, EnemyShape::GetScale(*Mesh, Part.Size));
	FTransform BoneOnCapsule;
	if (USkeletalMeshComponent* Body = EnemyBodyBone::Find(*GetOwner(), Part.Bone, BoneOnCapsule))
	{
		Mesh->SetupAttachment(Body, Part.Bone);
		Mesh->SetRelativeTransform(OnCapsule.GetRelativeTransform(BoneOnCapsule));
	}
	else if (USceneComponent* Parent = Part.Parent.IsNone() ? nullptr : FindObjectFast<USceneComponent>(GetOwner(), Part.Parent))
	{
		Mesh->SetupAttachment(Parent);
		// Where the class puts it: the part may have moved already (a client that joined later).
		const USceneComponent* Placed = Cast<USceneComponent>(Parent->GetArchetype());
		Mesh->SetRelativeTransform(OnCapsule.GetRelativeTransform(Placed->GetRelativeTransform()));
	}
	else
	{
		Mesh->SetRelativeTransform(OnCapsule);
	}
	Mesh->RegisterComponent();
	return Mesh;
}

void UEnemyLookComponent::ApplyPart(const int32 Index) const
{
	if (!PartMeshes.IsValidIndex(Index) || !PartMeshes[Index])
	{
		return;
	}
	const FEnemyLookPart& Part = Look.Parts[Index];
	// A part of what is gone (an exploded tank) is gone too.
	const USceneComponent* Parent = PartMeshes[Index]->GetAttachParent();
	const bool bParentShown = Part.Parent.IsNone() || !Parent || Parent->GetVisibleFlag();
	PartMeshes[Index]->SetVisibility(bParentShown && (Part.Group.IsNone() || IsGroupVisible(Part.Group)));
	EnemyShape::Paint(PartMaterials[Index], Part.bAccent ? Look.Accent : Look.Body, Part.Glow * (Part.Group.IsNone() ? 1.f : GetGroupGlow(Part.Group)));
}

void UEnemyLookComponent::SetGroupVisible(const FName Group, const bool bVisible)
{
	if (bVisible)
	{
		HiddenGroups.Remove(Group);
	}
	else
	{
		HiddenGroups.Add(Group);
	}
	for (int32 Index = 0; Index < PartMeshes.Num(); ++Index)
	{
		if (Look.Parts[Index].Group == Group)
		{
			ApplyPart(Index);
		}
	}
}

void UEnemyLookComponent::SetGroupGlow(const FName Group, const float Scale)
{
	GroupGlows.Add(Group, Scale);
	for (int32 Index = 0; Index < PartMeshes.Num(); ++Index)
	{
		if (Look.Parts[Index].Group == Group)
		{
			ApplyPart(Index);
		}
	}
}

float UEnemyLookComponent::GetGroupGlow(const FName Group) const
{
	const float* Scale = GroupGlows.Find(Group);
	return Scale ? *Scale : 1.f;
}

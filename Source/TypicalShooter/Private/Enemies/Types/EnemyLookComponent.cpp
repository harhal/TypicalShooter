#include "Enemies/Types/EnemyLookComponent.h"

#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace EnemyLookAssets
{
	const TCHAR* const MaterialPath = TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit");

	const TCHAR* MeshPath(const EEnemyLookShape Shape)
	{
		switch (Shape)
		{
		case EEnemyLookShape::Cylinder: return TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
		case EEnemyLookShape::Sphere: return TEXT("/Engine/BasicShapes/Sphere.Sphere");
		case EEnemyLookShape::Cone: return TEXT("/Engine/BasicShapes/Cone.Cone");
		default: return TEXT("/Engine/BasicShapes/Cube.Cube");
		}
	}

	/** The basic shapes are 100 cm across. */
	constexpr float ShapeSize = 100.f;
}

void UEnemyLookComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer || !GetOwner()->GetRootComponent())
	{
		return;
	}
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, EnemyLookAssets::MaterialPath);
	for (int32 Index = 0; Index < Look.Parts.Num(); ++Index)
	{
		PartMeshes.Add(BuildPart(Look.Parts[Index], Material));
		PartMaterials.Add(Material ? PartMeshes.Last()->CreateDynamicMaterialInstance(0, Material) : nullptr);
		ApplyPart(Index);
	}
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
	Tint->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Look.Body);
	Tint->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, FLinearColor::Black);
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

UStaticMeshComponent* UEnemyLookComponent::BuildPart(const FEnemyLookPart& Part, UMaterialInterface* Material)
{
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(GetOwner());
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, EnemyLookAssets::MeshPath(Part.Shape)));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	const FTransform OnCapsule(Part.Rotation, Part.Location, Part.Size / EnemyLookAssets::ShapeSize);
	FTransform BoneOnCapsule;
	if (USkeletalMeshComponent* Body = FindBone(Part.Bone, BoneOnCapsule))
	{
		Mesh->SetupAttachment(Body, Part.Bone);
		Mesh->SetRelativeTransform(OnCapsule.GetRelativeTransform(BoneOnCapsule));
	}
	else
	{
		Mesh->SetupAttachment(GetOwner()->GetRootComponent());
		Mesh->SetRelativeTransform(OnCapsule);
	}
	Mesh->RegisterComponent();
	return Mesh;
}

USkeletalMeshComponent* UEnemyLookComponent::FindBone(const FName Bone, FTransform& OutBoneOnCapsule) const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	const USkinnedAsset* Asset = Body ? Body->GetSkinnedAsset() : nullptr;
	const int32 Index = Asset && !Bone.IsNone() ? Asset->GetRefSkeleton().FindBoneIndex(Bone) : INDEX_NONE;
	if (Index == INDEX_NONE || Body->GetAttachParent() != GetOwner()->GetRootComponent())
	{
		return nullptr;
	}
	// The reference pose, so the part sits where authored whatever the body plays at the moment.
	OutBoneOnCapsule = FAnimationRuntime::GetComponentSpaceTransformRefPose(Asset->GetRefSkeleton(), Index) * Body->GetRelativeTransform();
	return Body;
}

void UEnemyLookComponent::ApplyPart(const int32 Index) const
{
	if (!PartMeshes.IsValidIndex(Index) || !PartMeshes[Index])
	{
		return;
	}
	const FEnemyLookPart& Part = Look.Parts[Index];
	PartMeshes[Index]->SetVisibility(Part.Group.IsNone() || IsGroupVisible(Part.Group));
	if (UMaterialInstanceDynamic* Material = PartMaterials[Index])
	{
		const FLinearColor Color = Part.bAccent ? Look.Accent : Look.Body;
		const float Glow = Part.Glow * (Part.Group.IsNone() ? 1.f : GetGroupGlow(Part.Group));
		Material->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Color);
		Material->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, Color * Glow);
	}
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

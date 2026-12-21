#include "LevelGen/GreyBox/LevelGreyBox.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInterface.h"

ALevelGreyBox::ALevelGreyBox()
{
	PrimaryActorTick.bCanEverTick = false;
	BoxMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray.MI_PrototypeGrid_Gray")));
}

void ALevelGreyBox::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildGeometry();
}

void ALevelGreyBox::RebuildGeometry()
{
	for (UActorComponent* Component : BuiltComponents)
	{
		if (IsValid(Component))
		{
			Component->DestroyComponent();
		}
	}
	BuiltComponents.Reset();
	BuildGeometry();
	// Art kit meshes dress the plain piece; a railing or a grate stays a grey box for now.
	if (GetVariant() == ELevelTileVariant::Default)
	{
		BuildKitParts();
	}
}

void ALevelGreyBox::HandleTileContext()
{
	RebuildGeometry();
}

void ALevelGreyBox::BuildKitParts()
{
	for (const FLevelKitPart& Part : KitParts)
	{
		UStaticMesh* Mesh = Part.Mesh.LoadSynchronous();
		if (!Mesh)
		{
			continue;
		}
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionProfileName(Part.bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Component->SetupAttachment(RootComponent);
		Component->SetRelativeTransform(Part.Transform);
		if (Part.bKeepMaterial)
		{
			Component->ComponentTags.Add(FLevelThemeColors::KeepMaterialTag);
		}
		AddBuiltComponent(Component);
	}
}

UStaticMeshComponent* ALevelGreyBox::AddBox(const FVector& Center, const FVector& HalfSize, const FRotator& Rotation)
{
	UStaticMesh* Mesh = BoxMesh.LoadSynchronous();
	if (!Mesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(this);
	Box->SetStaticMesh(Mesh);
	Box->SetMaterial(0, Material.LoadSynchronous());
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Box->SetupAttachment(RootComponent);
	// The engine cube is 100 cm with its pivot in the centre.
	const FVector MeshSize = Mesh->GetBoundingBox().GetSize();
	Box->SetRelativeTransform(FTransform(Rotation, Center, HalfSize * 2.0 / MeshSize.ComponentMax(FVector(1.0))));
	AddBuiltComponent(Box);
	return Box;
}

void ALevelGreyBox::AddBuiltComponent(UActorComponent* Component)
{
	Component->RegisterComponent();
	AddInstanceComponent(Component);
	BuiltComponents.Add(Component);
}

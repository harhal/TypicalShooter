#include "LevelGen/GreyBox/LevelGreyBox.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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
}

void ALevelGreyBox::HandleTileContext()
{
	RebuildGeometry();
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

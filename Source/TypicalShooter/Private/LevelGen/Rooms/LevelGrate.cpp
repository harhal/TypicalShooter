#include "LevelGen/Rooms/LevelGrate.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "UObject/ConstructorHelpers.h"

namespace LevelGrateImpl
{
	constexpr float SlabThickness = 20.f;

	/** Sight, the camera and shots pass; pawns and the rest are blocked. */
	void SetSeeThrough(UStaticMeshComponent& Mesh)
	{
		Mesh.SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Mesh.SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore); // projectiles
	}
}

ALevelGrate::ALevelGrate()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UStaticMeshComponent* Slab = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Slab%d"), Index));
		Slab->SetStaticMesh(Cube.Object);
		Slab->SetupAttachment(Root);
		Slab->SetVisibility(false);
		LevelGrateImpl::SetSeeThrough(*Slab);
		Slabs.Add(Slab);
	}
}

void ALevelGrate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	const float TileSize = FLevelRoomGeometry::FromSettings().TileSize;
	const float Circumradius = TileSize / UE_SQRT_3;
	// The walkable hex: three boxes across opposite faces (apothem TileSize / 2), turned by 60 degrees.
	for (int32 Index = 0; Index < Slabs.Num(); ++Index)
	{
		Slabs[Index]->SetRelativeRotation(FRotator(0.f, 60.f * Index, 0.f));
		Slabs[Index]->SetRelativeScale3D(FVector(TileSize * 0.98f, Circumradius * 0.98f, LevelGrateImpl::SlabThickness) / 100.f);
		Slabs[Index]->SetRelativeLocation(FVector(0.f, 0.f, -LevelGrateImpl::SlabThickness * 0.5f));
	}
	for (UStaticMeshComponent* Bar : Bars)
	{
		if (Bar)
		{
			Bar->DestroyComponent();
		}
	}
	Bars.Reset();
	UStaticMesh* Cube = Slabs[0]->GetStaticMesh();
	// Bars along X across the hex: at |Y| <= R/2 the hex spans the apothem, beyond it narrows to the corner at R.
	const float Apothem = TileSize * 0.5f;
	for (float Y = -Circumradius + BarSpacing * 0.5f; Y < Circumradius; Y += BarSpacing)
	{
		const float HalfLength = FMath::Min(Apothem, (Circumradius - FMath::Abs(Y)) * UE_SQRT_3) * 0.98f;
		UStaticMeshComponent* Bar = NewObject<UStaticMeshComponent>(this);
		Bar->SetStaticMesh(Cube);
		Bar->SetupAttachment(Root);
		Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bar->SetRelativeScale3D(FVector(HalfLength * 2.f, BarWidth, BarWidth) / 100.f);
		Bar->SetRelativeLocation(FVector(0.f, Y, -BarWidth * 0.5f));
		Bar->RegisterComponent();
		Bars.Add(Bar);
	}
}

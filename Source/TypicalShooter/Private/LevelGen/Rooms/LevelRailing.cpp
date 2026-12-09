#include "LevelGen/Rooms/LevelRailing.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "UObject/ConstructorHelpers.h"

ALevelRailing::ALevelRailing()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Bars[Index] = CreateDefaultSubobject<UStaticMeshComponent>(Index == 0 ? TEXT("LeftBar") : TEXT("RightBar"));
		Bars[Index]->SetStaticMesh(Cube.Object);
		Bars[Index]->SetupAttachment(Root);
		Bars[Index]->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
}

void ALevelRailing::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// The face: a hex side of the room tile.
	const float Side = FLevelRoomGeometry::FromSettings().TileSize / UE_SQRT_3;
	const float BarLength = Side * (1.f - GapShare) * 0.5f;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const float Sign = Index == 0 ? -1.f : 1.f;
		// The cube is 100 cm, centred.
		Bars[Index]->SetRelativeScale3D(FVector(Thickness, BarLength, Height) / 100.f);
		Bars[Index]->SetRelativeLocation(FVector(0.f, Sign * (Side - BarLength) * 0.5f, Height * 0.5f));
	}
}

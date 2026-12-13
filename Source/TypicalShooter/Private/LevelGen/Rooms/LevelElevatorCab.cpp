#include "LevelGen/Rooms/LevelElevatorCab.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ALevelElevatorCab::ALevelElevatorCab()
{
	bReplicates = true;
	bNetUseOwnerRelevancy = false;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Platform = CreateDefaultSubobject<USceneComponent>(TEXT("Platform"));
	Platform->SetupAttachment(RootComponent);
	Platform->SetMobility(EComponentMobility::Movable);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	for (int32 Index = 0; Index < PlatformPartCount; ++Index)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(*FString::Printf(TEXT("PlatformPart%d"), Index)));
		Part->SetupAttachment(Platform);
		Part->SetStaticMesh(CubeFinder.Object);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Part->SetCanEverAffectNavigation(false);
		PlatformParts.Add(Part);
	}
}

void ALevelElevatorCab::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelElevatorCab, TileSize);
}

void ALevelElevatorCab::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLayout();
}

void ALevelElevatorCab::PostNetReceive()
{
	Super::PostNetReceive();
	UpdateLayout();
}

void ALevelElevatorCab::UpdateLayout()
{
	const float Side = TileSize / UE_SQRT_3;
	UMaterialInterface* Material = PlatformMaterial.LoadSynchronous();
	for (int32 Index = 0; Index < PlatformParts.Num(); ++Index)
	{
		// Three slabs across opposite faces, turned by 60 degrees, cover the hex.
		UStaticMeshComponent* Part = PlatformParts[Index];
		Part->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -PlatformThickness * 0.5f), FRotator(0.f, 60.f * Index, 0.f));
		Part->SetRelativeScale3D(FVector(TileSize * 0.98f, Side * 0.98f, PlatformThickness) / 100.f);
		if (Material)
		{
			Part->SetMaterial(0, Material);
		}
	}
}

#include "LevelGen/Rooms/LevelElevatorCab.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace LevelElevatorCabImpl
{
	UStaticMeshComponent* MakeBox(AActor& Owner, const FName Name, USceneComponent* Parent, UStaticMesh* Cube)
	{
		UStaticMeshComponent* Box = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Box->SetupAttachment(Parent);
		Box->SetStaticMesh(Cube);
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Box->SetCanEverAffectNavigation(false);
		return Box;
	}
}

ALevelElevatorCab::ALevelElevatorCab()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Platform = CreateDefaultSubobject<USceneComponent>(TEXT("Platform"));
	Platform->SetupAttachment(RootComponent);
	Platform->SetMobility(EComponentMobility::Movable);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	for (int32 Index = 0; Index < PlatformPartCount; ++Index)
	{
		PlatformParts.Add(LevelElevatorCabImpl::MakeBox(*this, FName(*FString::Printf(TEXT("PlatformPart%d"), Index)), Platform, CubeFinder.Object));
	}
	Gate = LevelElevatorCabImpl::MakeBox(*this, TEXT("Gate"), RootComponent, CubeFinder.Object);
}

void ALevelElevatorCab::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelElevatorCab, TileSize);
	DOREPLIFETIME(ALevelElevatorCab, LayerHeight);
	DOREPLIFETIME(ALevelElevatorCab, DoorFace);
	DOREPLIFETIME(ALevelElevatorCab, RideFrom);
	DOREPLIFETIME(ALevelElevatorCab, RideTo);
	DOREPLIFETIME(ALevelElevatorCab, RideStartTime);
}

void ALevelElevatorCab::StartRide(const float From, const float To)
{
	RideFrom = From;
	RideTo = To;
	RideStartTime = GetTime();
	UpdateMotion();
	ForceNetUpdate();
}

void ALevelElevatorCab::RestAt(const float Height)
{
	RideFrom = Height;
	RideTo = Height;
	RideStartTime = -1.;
	UpdateMotion();
	ForceNetUpdate();
}

float ALevelElevatorCab::GetRideDuration() const
{
	return FMath::Max(FMath::Abs(RideTo - RideFrom) / Speed, 0.1f);
}

float ALevelElevatorCab::GetPlatformHeight() const
{
	if (RideStartTime < 0.)
	{
		return RideTo;
	}
	const float Alpha = FMath::Clamp(static_cast<float>((GetTime() - RideStartTime) / GetRideDuration()), 0.f, 1.f);
	return FMath::Lerp(RideFrom, RideTo, FMath::SmoothStep(0.f, 1.f, Alpha));
}

bool ALevelElevatorCab::IsRiding() const
{
	return RideStartTime >= 0. && GetTime() - RideStartTime < GetRideDuration();
}

bool ALevelElevatorCab::IsGateShut() const
{
	return IsRiding() || FMath::Abs(GetPlatformHeight()) > 1.f;
}

void ALevelElevatorCab::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateMotion();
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

double ALevelElevatorCab::GetTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.;
	}
	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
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
	const FRotator FaceYaw(0.f, 60.f * FMath::Max(DoorFace, 0), 0.f);
	Gate->SetRelativeLocationAndRotation(FaceYaw.Vector() * (TileSize * 0.5f - GateThickness) + FVector(0.f, 0.f, LayerHeight * 0.5f), FaceYaw);
	Gate->SetRelativeScale3D(FVector(GateThickness, Side, LayerHeight) / 100.f);
	UpdateMotion();
}

void ALevelElevatorCab::UpdateMotion()
{
	const FVector Location(0.f, 0.f, GetPlatformHeight());
	if (!Platform->GetRelativeLocation().Equals(Location, 0.01f))
	{
		Platform->SetRelativeLocation(Location);
	}
	const bool bShut = DoorFace != INDEX_NONE && IsGateShut();
	if (Gate->IsVisible() != bShut || Gate->GetCollisionEnabled() != (bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision))
	{
		Gate->SetVisibility(bShut);
		Gate->SetCollisionEnabled(bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
}

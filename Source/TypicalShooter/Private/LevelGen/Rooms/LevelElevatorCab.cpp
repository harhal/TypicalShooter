#include "LevelGen/Rooms/LevelElevatorCab.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace LevelElevatorCabImpl
{
	UStaticMeshComponent* MakeBox(AActor& Owner, const FName Name, USceneComponent* Parent, UStaticMesh* Cube, const bool bCollides)
	{
		UStaticMeshComponent* Box = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Box->SetupAttachment(Parent);
		Box->SetStaticMesh(Cube);
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetCollisionProfileName(bCollides ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Box->SetCanEverAffectNavigation(false);
		return Box;
	}

	FRotator FaceYaw(const int32 Face)
	{
		return FRotator(0.f, 60.f * Face, 0.f);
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	using LevelElevatorCabImpl::MakeBox;
	for (int32 Index = 0; Index < PlatformPartCount; ++Index)
	{
		PlatformParts.Add(MakeBox(*this, FName(*FString::Printf(TEXT("PlatformPart%d"), Index)), Platform, CubeFinder.Object, true));
	}
	Gate = MakeBox(*this, TEXT("Gate"), RootComponent, CubeFinder.Object, true);
	BarMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit")));
	for (int32 Face = 0; Face < FaceCount; ++Face)
	{
		TubeWalls.Add(MakeBox(*this, FName(*FString::Printf(TEXT("TubeWall%d"), Face)), RootComponent, CubeFinder.Object, false));
		for (int32 Bar = 0; Bar < BarsPerFace; ++Bar)
		{
			TubeBars.Add(MakeBox(*this, FName(*FString::Printf(TEXT("TubeBar%d_%d"), Face, Bar)), RootComponent, CubeFinder.Object, false));
		}
	}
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
	UpdateRide();
	ForceNetUpdate();
}

void ALevelElevatorCab::RestAt(const float Height)
{
	RideFrom = Height;
	RideTo = Height;
	RideStartTime = -1.;
	UpdateRide();
	ForceNetUpdate();
}

float ALevelElevatorCab::GetRideDuration() const
{
	return FMath::Max(FMath::Abs(RideTo - RideFrom) / Speed, MinRideDuration);
}

float ALevelElevatorCab::GetRideOffset() const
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

bool ALevelElevatorCab::IsTubeShown() const
{
	return !TubeWalls.IsEmpty() && TubeWalls[0]->IsVisible();
}

float ALevelElevatorCab::GetTubeScroll() const
{
	// The shaft passes by: the bars move against the cab's way.
	const float Spacing = LayerHeight / BarsPerFace;
	return FMath::Fmod(FMath::Fmod(-GetRideOffset(), Spacing) + Spacing, Spacing);
}

void ALevelElevatorCab::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Material = GetNetMode() == NM_DedicatedServer ? nullptr : BarMaterial.LoadSynchronous();
	if (!Material)
	{
		return;
	}
	UMaterialInstanceDynamic* Glow = UMaterialInstanceDynamic::Create(Material, this);
	Glow->SetVectorParameterValue(FLevelThemeColors::AccentParameter, BarColor);
	Glow->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, BarColor);
	for (UStaticMeshComponent* Bar : TubeBars)
	{
		Bar->SetMaterial(0, Glow);
	}
}

void ALevelElevatorCab::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateRide();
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
	using LevelElevatorCabImpl::FaceYaw;
	const float Side = TileSize / UE_SQRT_3;
	UMaterialInterface* Material = PlatformMaterial.LoadSynchronous();
	for (int32 Index = 0; Index < PlatformParts.Num(); ++Index)
	{
		// Three slabs across opposite faces, turned by 60 degrees, cover the hex.
		UStaticMeshComponent* Part = PlatformParts[Index];
		Part->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -PlatformThickness * 0.5f), FaceYaw(Index));
		Part->SetRelativeScale3D(FVector(TileSize * 0.98f, Side * 0.98f, PlatformThickness) / 100.f);
		if (Material)
		{
			Part->SetMaterial(0, Material);
		}
	}
	const FRotator DoorYaw = FaceYaw(FMath::Max(DoorFace, 0));
	Gate->SetRelativeLocationAndRotation(DoorYaw.Vector() * (TileSize * 0.5f - GateThickness) + FVector(0.f, 0.f, LayerHeight * 0.5f), DoorYaw);
	Gate->SetRelativeScale3D(FVector(GateThickness, Side, LayerHeight) / 100.f);
	// The tube stands just inside the gate, the bars just inside the tube.
	const float TubeDistance = TileSize * 0.5f - GateThickness * 2.f;
	for (int32 Face = 0; Face < TubeWalls.Num(); ++Face)
	{
		TubeWalls[Face]->SetRelativeLocationAndRotation(FaceYaw(Face).Vector() * TubeDistance + FVector(0.f, 0.f, LayerHeight * 0.5f), FaceYaw(Face));
		TubeWalls[Face]->SetRelativeScale3D(FVector(TubeThickness, TubeDistance * 2.f / UE_SQRT_3, LayerHeight) / 100.f);
	}
	for (int32 Index = 0; Index < TubeBars.Num(); ++Index)
	{
		TubeBars[Index]->SetRelativeRotation(FaceYaw(Index / BarsPerFace));
		TubeBars[Index]->SetRelativeScale3D(FVector(TubeThickness, TubeDistance * 2.f / UE_SQRT_3 * 0.9f, BarHeight) / 100.f);
	}
	UpdateRide();
}

void ALevelElevatorCab::UpdateRide()
{
	const bool bRiding = IsRiding();
	Gate->SetVisibility(DoorFace != INDEX_NONE && bRiding);
	Gate->SetCollisionEnabled(DoorFace != INDEX_NONE && bRiding ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	for (UStaticMeshComponent* Wall : TubeWalls)
	{
		Wall->SetVisibility(bRiding);
	}
	const float TubeDistance = TileSize * 0.5f - GateThickness * 2.f - TubeThickness;
	const float Spacing = LayerHeight / BarsPerFace;
	const float Scroll = GetTubeScroll();
	for (int32 Index = 0; Index < TubeBars.Num(); ++Index)
	{
		TubeBars[Index]->SetVisibility(bRiding);
		if (bRiding)
		{
			const float Height = Scroll + Spacing * (Index % BarsPerFace);
			TubeBars[Index]->SetRelativeLocation(LevelElevatorCabImpl::FaceYaw(Index / BarsPerFace).Vector() * TubeDistance + FVector(0.f, 0.f, Height));
		}
	}
}

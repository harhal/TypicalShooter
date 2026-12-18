#include "LevelGen/Rooms/LevelCover.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "UObject/ConstructorHelpers.h"

ALevelCover::ALevelCover()
{
	bReplicates = true;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body->SetStaticMesh(CubeFinder.Object);
	Body->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	for (TObjectPtr<UStaticMeshComponent>* Side : {&PillarSide60, &PillarSide120})
	{
		*Side = CreateDefaultSubobject<UStaticMeshComponent>(Side == &PillarSide60 ? TEXT("PillarSide60") : TEXT("PillarSide120"));
		(*Side)->SetupAttachment(RootComponent);
		(*Side)->SetStaticMesh(CubeFinder.Object);
		(*Side)->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	DamageReceiver = CreateDefaultSubobject<USimpleDamageReceiverComponent>(TEXT("DamageReceiver"));
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	DestructibleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
}

void ALevelCover::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelCover, Length);
	DOREPLIFETIME(ALevelCover, PillarHeight);
	DOREPLIFETIME(ALevelCover, Kind);
	DOREPLIFETIME(ALevelCover, bBroken);
}

void ALevelCover::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateShape();
}

void ALevelCover::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		DamageReceiver->GetDepletedDelegate().AddUObject(this, &ALevelCover::OnDepleted);
	}
	UpdateShape();
}

void ALevelCover::SetKind(const ELevelCoverKind InKind)
{
	Kind = InKind;
	DamageReceiver->MaxDurability = IsDestructible() ? DestructibleDurability : 1.f;
	UpdateShape();
}

bool ALevelCover::IsDestructible() const
{
	return Kind == ELevelCoverKind::DestructibleFull || Kind == ELevelCoverKind::DestructibleHalf;
}

float ALevelCover::GetHeight() const
{
	switch (Kind)
	{
	case ELevelCoverKind::Half:
	case ELevelCoverKind::DestructibleHalf: return HalfHeight;
	case ELevelCoverKind::Pillar: return PillarHeight;
	default: return FullHeight;
	}
}

FLevelCoverFootprint ALevelCover::GetFootprint() const
{
	FLevelCoverFootprint Footprint;
	Footprint.Centre = FVector2D(GetActorLocation());
	Footprint.Yaw = GetActorRotation().Yaw;
	Footprint.HalfExtents = Kind == ELevelCoverKind::Pillar ? FVector2D(PillarSize, PillarSize) * 0.5f : FVector2D(Thickness, Length) * 0.5f;
	return Footprint;
}

void ALevelCover::MagnetTo(const TArray<const ALevelCover*>& Beside, const float MaxShift)
{
	if (Kind != ELevelCoverKind::Pillar)
	{
		return;
	}
	TArray<FLevelCoverFootprint> Footprints;
	for (const ALevelCover* Other : Beside)
	{
		if (IsValid(Other) && Other != this)
		{
			Footprints.Add(Other->GetFootprint());
		}
	}
	const FVector2D Shift = LevelCoverMagnet::GetShift(FVector2D(GetActorLocation()), PillarSize * 0.5f, Footprints, MaxShift);
	SetActorLocation(GetActorLocation() + FVector(Shift, 0.f));
}

void ALevelCover::OnDepleted()
{
	if (!IsDestructible())
	{
		DamageReceiver->Restore();
		return;
	}
	bBroken = true;
	UpdateBroken();
}

void ALevelCover::OnRep_Cover()
{
	UpdateShape();
}

TArray<UStaticMeshComponent*> ALevelCover::GetParts() const
{
	return {Body.Get(), PillarSide60.Get(), PillarSide120.Get()};
}

void ALevelCover::UpdateShape()
{
	const bool bPillar = Kind == ELevelCoverKind::Pillar;
	const float Height = GetHeight();
	// A regular hexagon = three bars across its flats, a side long, turned by 60° (TileOccupancy R6).
	const FVector Size = bPillar ? FVector(PillarSize, PillarSize / UE_SQRT_3, Height) : FVector(Thickness, Length, Height);
	UMaterialInterface* Look = (IsDestructible() ? DestructibleMaterial : Material).LoadSynchronous();
	const TArray<UStaticMeshComponent*> Parts = GetParts();
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		Parts[Index]->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));
		Parts[Index]->SetRelativeRotation(FRotator(0.f, 60.f * Index, 0.f));
		Parts[Index]->SetRelativeScale3D(Size / 100.f);
		Parts[Index]->SetMaterial(0, Look);
	}
	UpdateBroken();
}

void ALevelCover::UpdateBroken()
{
	const TArray<UStaticMeshComponent*> Parts = GetParts();
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		// The pillar sides only on a pillar.
		const bool bShown = !bBroken && (Index == 0 || Kind == ELevelCoverKind::Pillar);
		Parts[Index]->SetVisibility(bShown);
		Parts[Index]->SetCollisionEnabled(bShown ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		// A hidden part (broken, or a pillar side of a slab) stays out of the navmesh (generated at runtime).
		Parts[Index]->SetCanEverAffectNavigation(bShown);
	}
}

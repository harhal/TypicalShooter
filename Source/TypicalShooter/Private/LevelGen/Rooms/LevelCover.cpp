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
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	DestructibleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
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

TArray<FLevelCoverFootprint> ALevelCover::GetFootprints() const
{
	if (Kind == ELevelCoverKind::Pillar)
	{
		// The pillar as its square across the flats (the magnet keeps a pillar off by its apothem).
		return {{FVector2D(GetActorLocation()), FVector2D(PillarSize, PillarSize) * 0.5f, float(GetActorRotation().Yaw)}};
	}
	TArray<FLevelCoverFootprint> Footprints;
	const FTransform Transform = GetActorTransform();
	for (const FPartShape& Part : GetPartShapes())
	{
		const FVector Centre = Transform.TransformPosition(FVector(Part.Offset, 0.f));
		Footprints.Add({FVector2D(Centre), FVector2D(Part.Size.X, Part.Size.Y) * 0.5f, float(GetActorRotation().Yaw) + Part.Yaw});
	}
	return Footprints;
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
			Footprints.Append(Other->GetFootprints());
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

TArray<ALevelCover::FPartShape> ALevelCover::GetPartShapes() const
{
	const float Height = GetHeight();
	if (Kind == ELevelCoverKind::Pillar)
	{
		// A regular hexagon = three bars across its flats, a side long, turned by 60° (TileOccupancy R6).
		const FVector Bar(PillarSize, PillarSize / UE_SQRT_3, Height);
		return {{Bar, FVector2D::ZeroVector, 0.f}, {Bar, FVector2D::ZeroVector, 60.f}, {Bar, FVector2D::ZeroVector, 120.f}};
	}
	if (Kind == ELevelCoverKind::Corner)
	{
		// From the cell's middle to its corners at +-60° (+X: the corner it opens towards), half of Length each; each wall
		// reaches back past the middle by half its thickness so the point has no notch (TileOccupancy R7, R8).
		const float Arm = Length * 0.5f;
		TArray<FPartShape> Walls;
		for (const float Side : {1.f, -1.f})
		{
			const FVector2D Along = FVector2D(FMath::Cos(FMath::DegreesToRadians(60.f * Side)), FMath::Sin(FMath::DegreesToRadians(60.f * Side)));
			Walls.Add({FVector(Thickness, Arm + Thickness * 0.5f, Height), Along * ((Arm - Thickness * 0.5f) * 0.5f), 60.f * Side - 90.f});
		}
		return Walls;
	}
	return {{FVector(Thickness, Length, Height), FVector2D::ZeroVector, 0.f}};
}

void ALevelCover::UpdateShape()
{
	const float Height = GetHeight();
	UMaterialInterface* Look = (IsDestructible() ? DestructibleMaterial : Material).LoadSynchronous();
	const TArray<UStaticMeshComponent*> Parts = GetParts();
	const TArray<FPartShape> Shapes = GetPartShapes();
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		const FPartShape& Shape = Shapes[FMath::Min(Index, Shapes.Num() - 1)];
		Parts[Index]->SetRelativeLocation(FVector(Shape.Offset, Height * 0.5f));
		Parts[Index]->SetRelativeRotation(FRotator(0.f, Shape.Yaw, 0.f));
		Parts[Index]->SetRelativeScale3D(Shape.Size / 100.f);
		Parts[Index]->SetMaterial(0, Look);
	}
	UpdateBroken();
}

void ALevelCover::UpdateBroken()
{
	const TArray<UStaticMeshComponent*> Parts = GetParts();
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		// As many parts as the kind has: a slab one, a corner two, a pillar three.
		const bool bShown = !bBroken && Index < GetPartShapes().Num();
		Parts[Index]->SetVisibility(bShown);
		Parts[Index]->SetCollisionEnabled(bShown ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		// A hidden part (broken, or a pillar side of a slab) stays out of the navmesh (generated at runtime).
		Parts[Index]->SetCanEverAffectNavigation(bShown);
	}
}

#include "LevelGen/Rooms/LevelCover.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Hex/HexFaces.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"

ALevelCover::ALevelCover()
{
	bReplicates = true;
	DamageReceiver = CreateDefaultSubobject<USimpleDamageReceiverComponent>(TEXT("DamageReceiver"));
}

void ALevelCover::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelCover, Length);
	DOREPLIFETIME(ALevelCover, PillarHeight);
	DOREPLIFETIME(ALevelCover, Kind);
	DOREPLIFETIME(ALevelCover, bBroken);
}

void ALevelCover::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		DamageReceiver->GetDepletedDelegate().AddUObject(this, &ALevelCover::OnDepleted);
	}
	OnShapeChanged();
	if (bBroken)
	{
		OnBroken(true);
	}
}

void ALevelCover::SetKind(const ELevelCoverKind InKind)
{
	Kind = InKind;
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
	for (const FWall& Wall : GetWalls())
	{
		const FVector Centre = Transform.TransformPosition(FVector(Wall.Offset, 0.f));
		Footprints.Add({FVector2D(Centre), FVector2D(Wall.Size.X, Wall.Size.Y) * 0.5f, float(GetActorRotation().Yaw) + Wall.Yaw});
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
	if (!Break())
	{
		DamageReceiver->Restore();
	}
}

bool ALevelCover::Break()
{
	return IsDestructible() && BreakNow();
}

bool ALevelCover::Smash()
{
	return CanBeSmashed() && BreakNow();
}

bool ALevelCover::CanBeSmashed() const
{
	return Kind != ELevelCoverKind::Pillar && !bBroken;
}

bool ALevelCover::BreakNow()
{
	if (!HasAuthority() || bBroken)
	{
		return false;
	}
	bBroken = true;
	OnRep_Broken();
	return true;
}

void ALevelCover::OnRep_Shape()
{
	// Before BeginPlay: that tells it.
	if (HasActorBegunPlay())
	{
		OnShapeChanged();
	}
}

void ALevelCover::OnRep_Broken()
{
	if (HasActorBegunPlay() && bBroken)
	{
		OnBroken(false);
	}
}

void ALevelCover::OnShapeChanged_Implementation()
{
}

void ALevelCover::OnBroken_Implementation(bool bInstant)
{
}

TArray<ALevelCover::FWall> ALevelCover::GetWalls() const
{
	const float Height = GetHeight();
	if (Kind == ELevelCoverKind::Pillar)
	{
		// A regular hexagon = three bars across its flats, a side long, turned by 60° (TileOccupancy R6).
		const FVector Bar(PillarSize, PillarSize / UE_SQRT_3, Height);
		TArray<FWall> Bars;
		for (int32 Index = 0; Index < HexFaces::Half; ++Index)
		{
			Bars.Add({Bar, FVector2D::ZeroVector, static_cast<float>(HexFaces::StepDegrees * Index)});
		}
		return Bars;
	}
	if (Kind == ELevelCoverKind::Corner)
	{
		// From the cell's middle to its corners at +-60° (+X: the corner it opens towards), half of Length each; each wall
		// reaches back past the middle by half its thickness so the point has no notch (TileOccupancy R7, R8).
		const float Arm = Length * 0.5f;
		TArray<FWall> Walls;
		for (const float Side : {1.f, -1.f})
		{
			const float Yaw = HexFaces::StepDegrees * Side;
			const FVector2D Along = FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
			Walls.Add({FVector(Thickness, Arm + Thickness * 0.5f, Height), Along * ((Arm - Thickness * 0.5f) * 0.5f), Yaw - 180.f / 2.f});
		}
		return Walls;
	}
	return {{FVector(Thickness, Length, Height), FVector2D::ZeroVector, 0.f}};
}

bool ALevelCover::FitWall(UStaticMeshComponent* Mesh, const int32 Index)
{
	if (!Mesh || !Mesh->GetStaticMesh())
	{
		return false;
	}
	const TArray<FWall> Walls = GetWalls();
	const bool bShown = !bBroken && Walls.IsValidIndex(Index);
	if (bShown)
	{
		const FWall& Wall = Walls[Index];
		const FBox Own = Mesh->GetStaticMesh()->GetBoundingBox();
		const FVector Scale = Wall.Size / Own.GetSize().ComponentMax(FVector(UE_KINDA_SMALL_NUMBER));
		const FRotator Rotation(0.f, Wall.Yaw, 0.f);
		const FVector Middle(Wall.Offset, Wall.Size.Z * 0.5f);
		Mesh->SetRelativeTransform(FTransform(Rotation, Middle - Rotation.RotateVector(Own.GetCenter() * Scale), Scale));
	}
	Mesh->SetVisibility(bShown);
	Mesh->SetCollisionEnabled(bShown ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	// A hidden wall stays out of the navmesh (generated at runtime).
	Mesh->SetCanEverAffectNavigation(bShown);
	return bShown;
}

#if WITH_EDITOR
EDataValidationResult ALevelCover::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	const float Smallest = FMath::Min(FMath::Min3(Length, Thickness, FullHeight), FMath::Min3(HalfHeight, PillarSize, PillarHeight));
	if (Smallest <= 0.f)
	{
		Context.AddError(INVTEXT("A cover needs all its sizes (Length, Thickness, FullHeight, HalfHeight, PillarSize, PillarHeight)."));
		return EDataValidationResult::Invalid;
	}
	if (DamageReceiver->MaxDurability <= 0.f)
	{
		Context.AddError(INVTEXT("A cover needs the durability of its destructible kinds (DamageReceiver)."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif

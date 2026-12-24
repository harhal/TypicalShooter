#include "LevelGen/Tiles/LevelChamferNiche.h"

#include "Components/PrimitiveComponent.h"
#include "LevelGen/Tiles/LevelTileParts.h"

namespace LevelChamferNichePrivate
{
	/** The size of Group's parts in world units, along the axes of Frame. */
	FVector GetSize(const USceneComponent& Group, const FTransform& Frame)
	{
		FBox Box(ForceInit);
		LevelTileParts::ForEach(Group, [&Box, &Frame](const UPrimitiveComponent& Part)
		{
			Box += Part.CalcBounds(Part.GetComponentTransform().GetRelativeTransform(Frame)).GetBox();
		});
		return Box.IsValid ? Box.GetSize() : FVector::ZeroVector;
	}
}

ALevelChamferNiche::ALevelChamferNiche()
{
	Niche = CreateDefaultSubobject<USceneComponent>(TEXT("Niche"));
	Niche->SetupAttachment(RootComponent);
	Plain = CreateDefaultSubobject<USceneComponent>(TEXT("Plain"));
	Plain->SetupAttachment(RootComponent);
}

void ALevelChamferNiche::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShowNicheOrWall();
}

void ALevelChamferNiche::HandleTileContext()
{
	ShowNicheOrWall();
}

void ALevelChamferNiche::ShowNicheOrWall()
{
	bHasNiche = FitsNiche();
	LevelTileParts::SetShown(*Niche, bHasNiche);
	LevelTileParts::SetShown(*Plain, !bHasNiche);
}

bool ALevelChamferNiche::FitsNiche() const
{
	const FTransform Frame(GetActorQuat(), GetActorLocation());
	const FVector NicheSize = LevelChamferNichePrivate::GetSize(*Niche, Frame);
	const FVector WallSize = LevelChamferNichePrivate::GetSize(*Plain, Frame);
	return GetTileContext().StackLayers <= 1 && NicheSize.Y <= WallSize.Y && WallSize.Z <= NicheSize.Z + UE_KINDA_SMALL_NUMBER;
}

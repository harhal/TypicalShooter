#include "LevelGen/Tiles/LevelChamferNiche.h"

#include "Components/PrimitiveComponent.h"

namespace LevelChamferNichePrivate
{
	template <typename TFunction>
	void ForEachPart(const USceneComponent& Group, TFunction&& Visit)
	{
		TArray<USceneComponent*> Children;
		Group.GetChildrenComponents(true, Children);
		for (USceneComponent* Child : Children)
		{
			if (UPrimitiveComponent* Part = Cast<UPrimitiveComponent>(Child))
			{
				Visit(*Part);
			}
		}
	}

	/** The size of Group's parts in world units, along the axes of Frame. */
	FVector GetSize(const USceneComponent& Group, const FTransform& Frame)
	{
		FBox Box(ForceInit);
		ForEachPart(Group, [&Box, &Frame](const UPrimitiveComponent& Part)
		{
			Box += Part.CalcBounds(Part.GetComponentTransform().GetRelativeTransform(Frame)).GetBox();
		});
		return Box.IsValid ? Box.GetSize() : FVector::ZeroVector;
	}

	void Hide(const USceneComponent& Group)
	{
		ForEachPart(Group, [](UPrimitiveComponent& Part)
		{
			Part.SetVisibility(false);
			Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		});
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
	// The builder stretches the actor to the chamfer's length and layers; the niche is not.
	Niche->SetRelativeScale3D(FTransform::GetSafeScaleReciprocal(GetActorScale3D()));
	bHasNiche = FitsNiche();
	// The blueprint's parts are made anew by every construction, shown.
	LevelChamferNichePrivate::Hide(bHasNiche ? *Plain : *Niche);
}

bool ALevelChamferNiche::FitsNiche() const
{
	const FTransform Frame(GetActorQuat(), GetActorLocation());
	const FVector NicheSize = LevelChamferNichePrivate::GetSize(*Niche, Frame);
	const FVector WallSize = LevelChamferNichePrivate::GetSize(*Plain, Frame);
	return NicheSize.Y <= WallSize.Y && WallSize.Z <= NicheSize.Z + UE_KINDA_SMALL_NUMBER;
}

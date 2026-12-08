#include "LevelGen/GreyBox/LevelGreyStripe.h"

#include "Components/StaticMeshComponent.h"
#include "LevelGen/LevelGenSettings.h"

void ALevelGreyStripe::BuildGeometry()
{
	// From the centre to the face: half the distance between opposite faces.
	const double Length = GetDefault<ULevelGenSettings>()->TileSize / 2.0;
	TArray<UStaticMeshComponent*> Boxes;
	Boxes.Add(AddBox(FVector(Length / 2.0, 0.0, Height / 2.0), FVector(Length / 2.0, Width / 2.0, Height / 2.0)));
	if (CrossLength > 0.f)
	{
		Boxes.Add(AddBox(FVector(Length - CrossInset, 0.0, Height / 2.0), FVector(Width / 2.0, CrossLength / 2.0, Height / 2.0)));
	}
	for (UStaticMeshComponent* Box : Boxes)
	{
		if (Box)
		{
			Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

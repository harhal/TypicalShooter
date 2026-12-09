#include "LevelGen/GreyBox/LevelGreyNiche.h"

#include "Components/StaticMeshComponent.h"
#include "LevelGen/LevelGenSettings.h"

void ALevelGreyNiche::SetSize(const float InWidth, const float InDepth)
{
	Width = InWidth;
	Depth = InDepth;
	RebuildGeometry();
}

void ALevelGreyNiche::BuildGeometry()
{
	const double LayerHeight = GetDefault<ULevelGenSettings>()->LayerHeight;
	const double HalfWidth = Width / 2.0;
	const double HalfThickness = WallThickness / 2.0;
	const double Opening = FMath::Clamp(static_cast<double>(OpeningHeight), 0.0, LayerHeight);
	// Sides and back close the niche towards the cut corner, the lintel closes the gap above the opening.
	for (const double Sign : {-1.0, 1.0})
	{
		AddBox(FVector(-Depth / 2.0, Sign * (HalfWidth + HalfThickness), LayerHeight / 2.0), FVector(Depth / 2.0, HalfThickness, LayerHeight / 2.0));
	}
	AddBox(FVector(-Depth - HalfThickness, 0.0, LayerHeight / 2.0), FVector(HalfThickness, HalfWidth + WallThickness, LayerHeight / 2.0));
	if (Opening < LayerHeight)
	{
		AddBox(FVector((HalfThickness - Depth) / 2.0, 0.0, (Opening + LayerHeight) / 2.0),
			FVector((Depth + HalfThickness) / 2.0, HalfWidth, (LayerHeight - Opening) / 2.0));
	}
	if (PropSize.GetMin() > 0.0)
	{
		UStaticMeshComponent* Prop = AddBox(FVector(-Depth + PropSize.X / 2.0, 0.0, PropHeight + PropSize.Z / 2.0), PropSize / 2.0);
		if (UMaterialInterface* Loaded = PropMaterial.LoadSynchronous())
		{
			Prop->SetMaterial(0, Loaded);
		}
	}
}

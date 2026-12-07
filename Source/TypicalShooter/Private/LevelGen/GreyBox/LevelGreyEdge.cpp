#include "LevelGen/GreyBox/LevelGreyEdge.h"

#include "NavLinkComponent.h"
#include "LevelGen/LevelGenSettings.h"

namespace LevelGreyEdge
{
	constexpr double StepDepth = 80.0;
	constexpr double StepWidthShare = 0.4;
}

ALevelGreyEdge::ALevelGreyEdge()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
}

void ALevelGreyEdge::BuildGeometry()
{
	const double Side = GetDefault<ULevelGenSettings>()->TileSize / FMath::Sqrt(3.0);
	if (WallHeight > 0.f)
	{
		// A bit wider than the face, so walls meeting at a corner close it.
		AddBox(FVector(0.0, 0.0, WallHeight / 2.0), FVector(WallThickness / 2.0, Side / 2.0 + WallThickness / 2.0, WallHeight / 2.0));
	}
	if (LedgeRise <= 0.f)
	{
		return;
	}

	// Steps on the lower side (+X), the highest one against the face.
	const int32 Count = FMath::Max(1, FMath::CeilToInt(LedgeRise / FMath::Max(MaxStepHeight, 1.f)));
	for (int32 Step = 1; Step < Count; ++Step)
	{
		const double Height = LedgeRise * Step / Count;
		const double NearX = (Count - 1 - Step) * LevelGreyEdge::StepDepth;
		AddBox(FVector(NearX + LevelGreyEdge::StepDepth / 2.0, 0.0, Height / 2.0),
			FVector(LevelGreyEdge::StepDepth / 2.0, Side * LevelGreyEdge::StepWidthShare / 2.0, Height / 2.0));
	}

	// Enemies drop down the ledge; climbing it needs a jump.
	UNavLinkComponent* Link = NewObject<UNavLinkComponent>(this);
	Link->Links.Reset();
	FNavigationLink Drop(FVector(-60.0, 0.0, LedgeRise), FVector((Count - 1) * LevelGreyEdge::StepDepth + 80.0, 0.0, 0.0));
	Drop.Direction = ENavLinkDirection::LeftToRight;
	Link->Links.Add(Drop);
	Link->SetupAttachment(RootComponent);
	AddBuiltComponent(Link);
}

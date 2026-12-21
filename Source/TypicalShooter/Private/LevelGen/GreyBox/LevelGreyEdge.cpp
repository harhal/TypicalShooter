#include "LevelGen/GreyBox/LevelGreyEdge.h"

#include "NavLinkComponent.h"
#include "LevelGen/LevelGenSettings.h"

namespace LevelGreyEdge
{
	constexpr double StepDepth = 80.0;
	constexpr double StepWidthShare = 0.4;
	constexpr double RailingHeight = 100.0;
	constexpr double RailingThickness = 15.0;
	/** Share of the face left open in the middle. */
	constexpr double RailingGapShare = 0.35;
}

ALevelGreyEdge::ALevelGreyEdge()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
}

void ALevelGreyEdge::BuildRailing()
{
	using namespace LevelGreyEdge;
	const double Side = GetDefault<ULevelGenSettings>()->TileSize / FMath::Sqrt(3.0);
	const double BarHalfLength = Side * (1.0 - RailingGapShare) / 4.0;
	for (const double Sign : {-1.0, 1.0})
	{
		AddBox(FVector(0.0, Sign * (Side / 2.0 - BarHalfLength), RailingHeight / 2.0),
			FVector(RailingThickness / 2.0, BarHalfLength, RailingHeight / 2.0));
	}
}

void ALevelGreyEdge::BuildGeometry()
{
	if (GetVariant() == ELevelTileVariant::Overlook)
	{
		BuildRailing();
		return;
	}
	const double Side = GetDefault<ULevelGenSettings>()->TileSize / FMath::Sqrt(3.0);
	if (WallHeight > 0.f)
	{
		// A bit wider than the face, so walls meeting at a corner close it.
		const double HalfWidth = Side / 2.0 + WallThickness / 2.0;
		const double HalfThickness = WallThickness / 2.0;
		const double DoorHalfWidth = FMath::Clamp(Doorway.X / 2.0, 0.0, HalfWidth);
		const double DoorHeight = FMath::Clamp(static_cast<double>(Doorway.Y), 0.0, static_cast<double>(WallHeight));
		if (DoorHalfWidth <= 0.0 || DoorHeight <= 0.0)
		{
			AddBox(FVector(0.0, 0.0, WallHeight / 2.0), FVector(HalfThickness, HalfWidth, WallHeight / 2.0));
		}
		else
		{
			const double SideHalf = (HalfWidth - DoorHalfWidth) / 2.0;
			for (const double Sign : {-1.0, 1.0})
			{
				AddBox(FVector(0.0, Sign * (DoorHalfWidth + SideHalf), WallHeight / 2.0), FVector(HalfThickness, SideHalf, WallHeight / 2.0));
			}
			if (DoorHeight < WallHeight)
			{
				AddBox(FVector(0.0, 0.0, (DoorHeight + WallHeight) / 2.0), FVector(HalfThickness, DoorHalfWidth, (WallHeight - DoorHeight) / 2.0));
			}
		}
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

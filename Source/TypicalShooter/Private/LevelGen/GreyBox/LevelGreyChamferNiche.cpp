#include "LevelGen/GreyBox/LevelGreyChamferNiche.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"

ALevelGreyChamferNiche::ALevelGreyChamferNiche()
{
	Slot = CreateDefaultSubobject<ULevelSlotComponent>(TEXT("Slot"));
	Slot->SetupAttachment(RootComponent);
	Slot->SetRelativeLocation(FVector(-15.0, 0.0, Sill));
	Slot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::Target, ELevelSlotKind::Destructible, ELevelSlotKind::Button, ELevelSlotKind::Mechanism});
}

void ALevelGreyChamferNiche::BuildGeometry()
{
	const FVector Scale = GetActorScale3D();
	const double LengthScale = FMath::Max(Scale.Y, UE_KINDA_SMALL_NUMBER);
	// As ALevelGreyChamfer: half a thickness longer at both ends.
	const double HalfLength = 50.0 * LengthScale + WallThickness / 2.0;
	constexpr double HalfWidth = Width / 2.0;
	if (Scale.Z > 1.5 || HalfLength < HalfWidth + 50.0)
	{
		Super::BuildGeometry();
		return;
	}
	const double Height = GetDefault<ULevelGenSettings>()->LayerHeight;
	const double HalfWall = WallThickness / 2.0;
	// From corner to corner in world units along the chamfer, whatever its scale.
	auto AddSolid = [this, LengthScale](const FVector& Min, const FVector& Max)
	{
		const FVector Unscale(1.0, 1.0 / LengthScale, 1.0);
		AddBox((Min + Max) / 2.0 * Unscale, (Max - Min) / 2.0 * Unscale);
	};
	// The wall beside, under and over the opening, deep enough to frame the niche.
	for (const double Side : {-1.0, 1.0})
	{
		const double Inner = Side * HalfWidth;
		const double Outer = Side * HalfLength;
		AddSolid(FVector(-HalfWall, FMath::Min(Inner, Outer), 0.0), FVector(HalfWall, FMath::Max(Inner, Outer), Height));
		const double Cheek = Side * (HalfWidth + CheekThickness);
		AddSolid(FVector(-Depth, FMath::Min(Inner, Cheek), 0.0), FVector(-HalfWall, FMath::Max(Inner, Cheek), Height));
	}
	AddSolid(FVector(-Depth, -HalfWidth, 0.0), FVector(HalfWall, HalfWidth, Sill));
	AddSolid(FVector(-Depth, -HalfWidth, Top), FVector(HalfWall, HalfWidth, Height));
	AddSolid(FVector(-Depth - BackThickness, -HalfWidth - CheekThickness, 0.0), FVector(-Depth, HalfWidth + CheekThickness, Height));
}

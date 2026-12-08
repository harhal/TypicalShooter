#include "LevelGen/GreyBox/LevelGreyChamfer.h"

#include "LevelGen/LevelGenSettings.h"

void ALevelGreyChamfer::BuildGeometry()
{
	const double Height = GetDefault<ULevelGenSettings>()->LayerHeight;
	// Half a thickness longer at both ends (in world units, whatever the length scale), so it meets the hex walls.
	const double LengthScale = FMath::Max(GetActorScale3D().Y, UE_KINDA_SMALL_NUMBER);
	const double HalfLength = 50.0 + WallThickness / 2.0 / LengthScale;
	AddBox(FVector(0.0, 0.0, Height / 2.0), FVector(WallThickness / 2.0, HalfLength, Height / 2.0));
}

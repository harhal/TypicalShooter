#include "LevelGen/GreyBox/LevelGreyRamp.h"

#include "LevelGen/LevelGenSettings.h"

void ALevelGreyRamp::BuildGeometry()
{
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const double Run = Settings->TileSize;
	const double Rise = Settings->LayerHeight;
	const double Side = Settings->TileSize / FMath::Sqrt(3.0);
	const double Length = FMath::Sqrt(Run * Run + Rise * Rise);
	const FRotator Rotation(FMath::RadiansToDegrees(FMath::Atan2(Rise, Run)), 0.0, 0.0);
	// The top surface runs from (-Run / 2, 0) to (Run / 2, Rise); the slab hangs below it.
	const FVector TopMiddle(0.0, 0.0, Rise / 2.0);
	const FVector Center = TopMiddle - Rotation.RotateVector(FVector::UpVector) * (Thickness / 2.0);
	AddBox(Center, FVector(Length / 2.0, Side / 2.0, Thickness / 2.0), Rotation);
}

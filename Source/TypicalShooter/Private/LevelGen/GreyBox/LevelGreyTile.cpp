#include "LevelGen/GreyBox/LevelGreyTile.h"

#include "Hex/HexFaces.h"
#include "LevelGen/LevelGenSettings.h"

ALevelGreyTile::ALevelGreyTile()
{
	FaceRise.Init(0, HexFaces::Num);
}

void ALevelGreyTile::BuildGeometry()
{
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const double Apothem = Settings->TileSize / 2.0;
	const double Side = Settings->TileSize / FMath::Sqrt(3.0);

	// A hex = three bands between opposite faces, each as wide as a face.
	for (int32 Band = 0; Band < HexFaces::Num / 2; ++Band)
	{
		AddBox(FVector(0.0, 0.0, -SlabDepth / 2.0), FVector(Apothem, Side / 2.0, SlabDepth / 2.0), FRotator(0.0, 60.0 * Band, 0.0));
	}

	for (int32 Face = 0; Face < FaceRise.Num(); ++Face)
	{
		const double Rise = FaceRise[Face] * Settings->HeightStep;
		if (Rise <= 0.0)
		{
			continue;
		}
		// A slab from the centre (floor) to the face (Rise), as thick as the rise, so nothing is hollow under it.
		const double Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Apothem));
		const double Length = FMath::Sqrt(Apothem * Apothem + Rise * Rise);
		const FRotator Rotation(Pitch, 60.0 * Face, 0.0);
		const FVector TopMiddle = Rotation.RotateVector(FVector(Length / 2.0, 0.0, 0.0));
		const FVector Center = TopMiddle - Rotation.RotateVector(FVector::UpVector) * (Rise / 2.0);
		AddBox(Center, FVector(Length / 2.0, Side / 2.0, Rise / 2.0), Rotation);
	}
}

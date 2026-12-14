#include "LevelGen/GreyBox/LevelGreyProp.h"

void ALevelGreyProp::BuildGeometry()
{
	// Zero size: no box, only kit parts (SlumsBiome R4).
	if (!Size.IsNearlyZero())
	{
		AddBox(FVector(0.0, 0.0, Size.Z / 2.0), Size / 2.0);
	}
}

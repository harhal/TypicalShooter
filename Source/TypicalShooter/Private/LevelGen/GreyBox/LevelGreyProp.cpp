#include "LevelGen/GreyBox/LevelGreyProp.h"

void ALevelGreyProp::BuildGeometry()
{
	AddBox(FVector(0.0, 0.0, Size.Z / 2.0), Size / 2.0);
}

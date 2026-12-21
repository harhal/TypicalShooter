#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"

#include "Components/StaticMeshComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

ALevelGreySpawnHatch::ALevelGreySpawnHatch()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	Point = CreateDefaultSubobject<ULevelSpawnPointComponent>(TEXT("SpawnPoint"));
	Point->SetupAttachment(RootComponent);
}

void ALevelGreySpawnHatch::BuildGeometry()
{
	// A low frame of four bars: walkable, nothing to hide behind.
	constexpr double Bar = 10.0;
	constexpr double Height = 4.0;
	for (const double Sign : {-1.0, 1.0})
	{
		for (const bool bAlongX : {true, false})
		{
			const FVector Center = bAlongX ? FVector(0.0, Sign * HalfSize, Height / 2.0) : FVector(Sign * HalfSize, 0.0, Height / 2.0);
			const FVector Half = bAlongX ? FVector(HalfSize, Bar / 2.0, Height / 2.0) : FVector(Bar / 2.0, HalfSize, Height / 2.0);
			AddBox(Center, Half)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

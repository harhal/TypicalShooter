#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"

#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

ALevelGreyRewardPodium::ALevelGreyRewardPodium()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	Point = CreateDefaultSubobject<ULevelRewardPointComponent>(TEXT("RewardPoint"));
	Point->SetupAttachment(RootComponent);
	Point->SetRelativeLocation(FVector(0.0, 0.0, Height));
	PowerLamps = CreateDefaultSubobject<ULevelPowerLampsComponent>(TEXT("PowerLamps"));
	PowerLamps->SetupAttachment(RootComponent);
	PowerLamps->SetRelativeLocation(FVector(0.0, 0.0, LampHeight));
}

void ALevelGreyRewardPodium::BuildGeometry()
{
	AddBox(FVector(0.0, 0.0, Height / 2.0), FVector(HalfSize, HalfSize, Height / 2.0));
}

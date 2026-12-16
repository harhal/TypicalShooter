#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"

#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

ALevelGreyRewardPodium::ALevelGreyRewardPodium()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	Point = CreateDefaultSubobject<ULevelRewardPointComponent>(TEXT("RewardPoint"));
	Point->SetupAttachment(RootComponent);
	Point->SetRelativeLocation(FVector(0.0, 0.0, Height));
	LampSlot = CreateDefaultSubobject<ULevelSlotComponent>(TEXT("LampSlot"));
	LampSlot->SetupAttachment(RootComponent);
	LampSlot->SetRelativeLocation(FVector(0.0, 0.0, LampSlotHeight));
	LampSlot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::Lamps});
}

void ALevelGreyRewardPodium::BuildGeometry()
{
	AddBox(FVector(0.0, 0.0, Height / 2.0), FVector(HalfSize, HalfSize, Height / 2.0));
}

#include "LevelGen/GreyBox/LevelGreyWallNiche.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"

ALevelGreyWallNiche::ALevelGreyWallNiche()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	Slot = CreateDefaultSubobject<ULevelTriggerSlotComponent>(TEXT("Slot"));
	Slot->SetupAttachment(RootComponent);
	// The trigger stands on the sill at the front of the recess, facing the room, so shots from an angle reach it past the
	// jambs; set here, as slots are read from the class default.
	Slot->SetRelativeLocationAndRotation(FVector(-WallThickness / 2.0, 0.0, SillHeight + 60.0), FRotator(0.0, 180.0, 0.0));
	Slot->Kinds = ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Target, EArenaTriggerKind::Destructible, EArenaTriggerKind::Button});
}

void ALevelGreyWallNiche::BuildGeometry()
{
	const double Height = GetDefault<ULevelGenSettings>()->LayerHeight;
	// As wide as a grey wall: walls meeting at a corner close it.
	const double HalfWidth = GetDefault<ULevelGenSettings>()->TileSize / FMath::Sqrt(3.0) / 2.0 + WallThickness / 2.0;
	const double HalfThickness = WallThickness / 2.0;
	const double RecessHalf = FMath::Clamp(Recess.X / 2.0, 0.0, HalfWidth - 10.0);
	const double Bottom = FMath::Clamp(static_cast<double>(SillHeight), 0.0, Height);
	const double Top = FMath::Clamp(Bottom + Recess.Y, Bottom, Height);
	const double SideHalf = (HalfWidth - RecessHalf) / 2.0;
	for (const double Sign : {-1.0, 1.0})
	{
		AddBox(FVector(0.0, Sign * (RecessHalf + SideHalf), Height / 2.0), FVector(HalfThickness, SideHalf, Height / 2.0));
	}
	AddBox(FVector(0.0, 0.0, Bottom / 2.0), FVector(HalfThickness, RecessHalf, Bottom / 2.0));
	AddBox(FVector(0.0, 0.0, (Top + Height) / 2.0), FVector(HalfThickness, RecessHalf, (Height - Top) / 2.0));
	AddBox(FVector(HalfThickness - BackThickness / 2.0, 0.0, (Bottom + Top) / 2.0), FVector(BackThickness / 2.0, RecessHalf, (Top - Bottom) / 2.0));
}

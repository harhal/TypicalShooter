#include "LevelGen/Tiles/LevelTileActor.h"

#include "Components/BoxComponent.h"
#include "LevelGen/Tiles/LevelTileVariantComponent.h"

ALevelTileActor::ALevelTileActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	BoundsPreview = CreateDefaultSubobject<UBoxComponent>(TEXT("TileBoundsPreview"));
	BoundsPreview->SetupAttachment(RootComponent);
	BoundsPreview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundsPreview->SetHiddenInGame(true);
	BoundsPreview->SetIsVisualizationComponent(true);
}

void ALevelTileActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (BoundsPreview)
	{
		BoundsPreview->SetBoxExtent(PreviewBoundsExtent);
	}
	ULevelTileVariantComponent::Show(*this, TileContext.Variant);
}

void ALevelTileActor::SetTileContext(const FLevelTileContext& Context)
{
	TileContext = Context;
	ULevelTileVariantComponent::Show(*this, TileContext.Variant);
	HandleTileContext();
	OnTileContextApplied(Context);
}

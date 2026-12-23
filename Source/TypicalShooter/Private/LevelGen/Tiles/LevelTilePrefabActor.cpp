#include "LevelGen/Tiles/LevelTilePrefabActor.h"

#include "Components/BoxComponent.h"
#include "LevelGen/Tiles/LevelTileVariantComponent.h"

ALevelTilePrefabActor::ALevelTilePrefabActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	BoundsPreview = CreateDefaultSubobject<UBoxComponent>(TEXT("TileBoundsPreview"));
	BoundsPreview->SetupAttachment(RootComponent);
	BoundsPreview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundsPreview->SetHiddenInGame(true);
	BoundsPreview->SetIsVisualizationComponent(true);
	BoundsPreview->ShapeColor = FColor(40, 220, 100);
}

void ALevelTilePrefabActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (BoundsPreview)
	{
		BoundsPreview->SetBoxExtent(PreviewBoundsExtent);
	}
	ULevelTileVariantComponent::Show(*this, TileContext.Variant);
}

void ALevelTilePrefabActor::SetTileContext(const FLevelTilePrefabContext& Context)
{
	TileContext = Context;
	ULevelTileVariantComponent::Show(*this, TileContext.Variant);
	HandleTileContext();
	OnTileContextApplied(Context);
}

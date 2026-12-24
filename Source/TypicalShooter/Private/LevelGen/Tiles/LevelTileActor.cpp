#include "LevelGen/Tiles/LevelTileActor.h"

#include "Components/BoxComponent.h"
#include "LevelGen/Tiles/LevelTileVariantComponent.h"

#if WITH_EDITOR
#include "PreviewScene.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#endif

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

#if WITH_EDITOR
EDataValidationResult ALevelTileActor::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (!HasAnyFlags(RF_ClassDefaultObject) || GetClass()->HasAnyClassFlags(CLASS_Abstract))
	{
		return Result;
	}
	FPreviewScene Scene;
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Scene.GetWorld(), GetClass(), FLevelRoomGeometry::FromSettings());
	return CombineDataValidationResults(Result, LevelTileValidation::Report(Issues, Context));
}
#endif

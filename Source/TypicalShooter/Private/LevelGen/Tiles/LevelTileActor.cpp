#include "LevelGen/Tiles/LevelTileActor.h"

#include "Components/SceneComponent.h"
#include "LevelGen/Tiles/LevelTileVariantComponent.h"

#if WITH_EDITOR
#include "PreviewScene.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#endif

ALevelTileActor::ALevelTileActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelTileActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ULevelTileVariantComponent::Show(*this, TileContext.Variant);
#if WITH_EDITOR
	OnConstructed().Broadcast(*this);
#endif
}

void ALevelTileActor::SetTileContext(const FLevelTileContext& Context)
{
	TileContext = Context;
	ULevelTileVariantComponent::Show(*this, TileContext.Variant);
	HandleTileContext();
	OnTileContextApplied(Context);
}

#if WITH_EDITOR
ALevelTileActor::FOnConstructed& ALevelTileActor::OnConstructed()
{
	static FOnConstructed Event;
	return Event;
}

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

// Measuring a tile prefab: spawned at the origin of a world, its bounds and collision (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileMeasure.h"

#include "Components/PrimitiveComponent.h"
#include "Components/ShapeComponent.h"
#include "Engine/World.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelSlots.h"

FLevelTileMeasure LevelTileMeasure::Measure(UWorld& World, UClass& Prefab)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	AActor* Actor = Prefab.IsChildOf<AActor>() ? World.SpawnActor<AActor>(&Prefab, FTransform::Identity, Params) : nullptr;
	if (!Actor)
	{
		return FLevelTileMeasure();
	}
	const FLevelTileMeasure Result = MeasureActor(*Actor, FTransform::Identity);
	World.DestroyActor(Actor);
	return Result;
}

FLevelTileMeasure LevelTileMeasure::MeasureActor(const AActor& Actor, const FTransform& Placement)
{
	FLevelTileMeasure Result;
	const ALevelTileActor* Tile = Cast<ALevelTileActor>(&Actor);
	const USceneComponent* Part = Tile ? Tile->GetThemedPart() : nullptr;
	Actor.ForEachComponent<UPrimitiveComponent>(false, [&Result, &Placement, Part](const UPrimitiveComponent* Component)
	{
		// A part the prefab turned off in this place (LevelChamferNiche) is not there.
		const bool bTurnedOff = !Component->GetVisibleFlag() && !Component->IsCollisionEnabled();
		// A zone that only senses pawns (ALevelDoor::Approach) may reach out of the tile.
		const bool bZone = Component->IsA<UShapeComponent>() && Component->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block;
		if (!Component->IsRegistered() || Component->IsEditorOnly() || bTurnedOff || bZone)
		{
			return;
		}
		Result.Bounds += Component->CalcBounds(Component->GetComponentTransform().GetRelativeTransform(Placement)).GetBox();
		const bool bBlocks = Component->IsCollisionEnabled() && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
		Result.bBlocksPawn |= bBlocks;
		Result.bThemedPartBlocksPawn |= bBlocks && Part && Component->IsAttachedTo(Part);
	});
	// Points and slots from the class, as the builder reads them (LevelGenerationRules B4).
	Result.Slots = LevelSlots::Collect(Actor.GetClass());
	Result.Points = LevelTilePoints::Collect(Actor.GetClass());
	return Result;
}

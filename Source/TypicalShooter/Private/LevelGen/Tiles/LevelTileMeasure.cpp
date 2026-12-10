// Measuring a tile prefab: spawned at the origin of a world, its bounds and collision (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileMeasure.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

FLevelTileMeasure LevelTileMeasure::Measure(UWorld& World, UClass& Prefab)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	AActor* Actor = Prefab.IsChildOf<AActor>() ? World.SpawnActor<AActor>(&Prefab, FTransform::Identity, Params) : nullptr;
	FLevelTileMeasure Result;
	if (!Actor)
	{
		return Result;
	}
	Actor->ForEachComponent<UPrimitiveComponent>(false, [&Result](const UPrimitiveComponent* Component)
	{
		if (!Component->IsRegistered() || Component->IsEditorOnly())
		{
			return;
		}
		Result.Bounds += Component->Bounds.GetBox();
		Result.bBlocksPawn |= Component->IsCollisionEnabled() && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	});
	World.DestroyActor(Actor);
	return Result;
}

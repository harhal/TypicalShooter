// A multi-tile structure (CoreEditor R5): a rigid template of cells with parts (separate prefabs) standing on them, e.g. a
// laser emitter and its catcher; placed and turned as one.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCellsTile.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelStructureTile.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelStructureTile : public ULevelCellsTile
{
	GENERATED_BODY()

public:
	ULevelStructureTile();

	/** What the structure is made of; the tile's own Prefab is not used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure", meta = (TitleProperty = "{Prefab} {Offset}"))
	TArray<FLevelStructurePart> Parts;

	/** The parts with the structure's anchor on Anchor, turned by Steps (cells as LevelTileCells::Place, faces along). */
	TArray<FLevelStructurePartPlacement> PlaceParts(const FLevelCell& Anchor, int32 Steps) const;

	/** Where a placed part stands: its cell's floor, +X towards its face. */
	static FTransform GetPartTransform(const FLevelStructurePartPlacement& Placement, const FLevelRoomGeometry& Geometry);
};

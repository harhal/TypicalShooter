// A multi-tile structure (CoreEditor R5): a rigid template of cells with parts (separate prefabs) standing on them, e.g. a
// laser emitter and its catcher; placed and turned as one.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"
#include "HhAxialCoord.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCellsTile.h"
#include "LevelStructureTile.generated.h"

/** One part of a structure: a prefab on one of its cells. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelStructurePart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TSoftClassPtr<AActor> Prefab;

	/** The cell it stands on, an offset from the structure's anchor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FHhAxialCoord Offset;

	/** The face of its cell the part's +X points at (EHexFace: 0 = Right, clockwise). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = 0, ClampMax = 5))
	int32 Facing = 0;
};

/** A part placed with its structure. */
struct TYPICALSHOOTER_API FLevelStructurePartPlacement
{
	/** Index in the structure's Parts. */
	int32 Part = INDEX_NONE;
	TSoftClassPtr<AActor> Prefab;
	FLevelCell Cell;
	EHexFace Face = EHexFace::Right;
};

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

// A multi-tile structure (CoreEditor R5, TileActor R12): a rigid template of cells with parts (prefabs of their own)
// standing on them, e.g. a laser emitter and its catcher; placed and turned as one. The actor itself is never spawned in a
// level: its class holds the template.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"
#include "HhAxialCoord.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelStructureTileActor.generated.h"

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

UCLASS()
class TYPICALSHOOTER_API ALevelStructureTileActor : public ALevelCellsTileActor
{
	GENERATED_BODY()

public:
	ALevelStructureTileActor();

	/** What the structure is made of. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Structure", meta = (TitleProperty = "{Prefab} {Offset}"))
	TArray<FLevelStructurePart> Parts;

	/** The parts with the structure's anchor on Anchor, turned by Steps (cells as LevelTileCells::Place, faces along). */
	TArray<FLevelStructurePartPlacement> PlaceParts(const FLevelCell& Anchor, int32 Steps) const { return PlaceParts(Parts, Anchor, Steps); }
	static TArray<FLevelStructurePartPlacement> PlaceParts(const TArray<FLevelStructurePart>& Parts, const FLevelCell& Anchor, int32 Steps);

	/** Where a placed part stands: its cell's floor, +X towards its face. */
	static FTransform GetPartTransform(const FLevelStructurePartPlacement& Placement, const FLevelRoomGeometry& Geometry);
};

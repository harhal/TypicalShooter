// A cell of a multi-cell tile's template (a room core, CoreEditor R1): its offset from the anchor and the role the
// generator gives it. Pure.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelTileCell.generated.h"

/** What a template cell is to the generator (CoreEditor R1, R2). */
UENUM(BlueprintType)
enum class ELevelTileCellRole : uint8
{
	/** Solid: nobody walks through it. */
	Solid,
	/** Cover: blocks like Solid and counts towards the arena's cover share. */
	Cover,
	/** The structure's own walkable floor; no other tile stands here. */
	Walkable,
	/** Walkable, and the generator may put a tile of its own here (cover, a point tile). */
	Free,
	/** Walkable; a spawn point of the prefab stands here. */
	SpawnPoint,
	/** Walkable; a reward point of the prefab stands here. */
	RewardPoint,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTileCell
{
	GENERATED_BODY()

	/** Axial offset from the anchor cell (the prefab's origin). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cell")
	FHhAxialCoord Offset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cell")
	ELevelTileCellRole Role = ELevelTileCellRole::Solid;
};

/** A template cell placed on a level cell. */
struct TYPICALSHOOTER_API FLevelPlacedTileCell
{
	FLevelCell Cell;
	ELevelTileCellRole Role = ELevelTileCellRole::Solid;
};

namespace LevelTileCells
{
	/** Solid and Cover cells block the way (CoreEditor R2). */
	TYPICALSHOOTER_API bool IsBlocking(ELevelTileCellRole Role);

	/** The role's colour in the editor's cell grid and the tile preview (CoreEditor R4). */
	TYPICALSHOOTER_API FLinearColor GetColor(ELevelTileCellRole Role);

	/** Every offset as a Solid cell, in order (the old core footprint). */
	TYPICALSHOOTER_API TArray<FLevelTileCell> MakeSolid(const TArray<FHhAxialCoord>& Offsets);

	/** The offsets of Cells, in order (repeats kept). */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> GetOffsets(const TArray<FLevelTileCell>& Cells);

	/**
	 * Cells rotated by Steps (LevelCoreFootprint::Rotate) and moved to Anchor, on its layer; a repeated offset keeps its
	 * first role. No cells = the anchor alone, Solid.
	 */
	TYPICALSHOOTER_API TArray<FLevelPlacedTileCell> Place(const TArray<FLevelTileCell>& Cells, const FLevelCell& Anchor, int32 Steps);
}

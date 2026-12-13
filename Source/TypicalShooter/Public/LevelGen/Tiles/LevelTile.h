// A level tile: a prefab with a role in the level geometry, a weight and filters (LevelTiles R1).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelTile.generated.h"

/** Which piece of a layered level a tile stands for (placement rules: FLevelRoomsBiome's fields of the same name). */
UENUM(BlueprintType)
enum class ELevelTileRole : uint8
{
	Floor,
	Ramp,
	Wall,
	Doorway,
	Stripe,
	/** A corridor stripe ending at a door. */
	DoorStripe,
	Chamfer,
	Railing,
	Grate,
	/** Wall decor in a cut corridor corner. */
	Niche,
	/** Decor by a wall of an arena cell, facing the wall (+X); may carry puzzle trigger slots (PuzzleSlots R4). */
	Decor,
	/** A floor-to-ceiling pillar on an arena (ALevelCover); may carry trigger slots (PuzzleSlots R4). */
	Pillar,
	/** An arena wall segment with a recess, in place of a wall; may carry trigger slots (PuzzleSlots R6). */
	WallNiche,
	/** A room core (ULevelCoreTile): a multi-cell structure a room's role picks (LevelGenerationRules B1). */
	Core,
	/** A floor prop on an arena cell enemies appear from (a hatch, a portal); carries spawn points (LevelGenerationRules B4a). */
	SpawnPoint,
	/** A prop on a reward's cell the reward container stands on (a podium, an altar, a safe); carries a reward point (B4a). */
	RewardPoint,
	/** Decor in a cell corner between two walls, +X into the corner (LevelGenerationRules B11). */
	CornerDecor,
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile")
	ELevelTileRole Role = ELevelTileRole::Floor;

	/** Spawned where the builder puts a piece of the role. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile")
	TSoftClassPtr<AActor> Prefab;

	/** Chance among the tiles picked for the same piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** Only in rooms of these kinds; empty = any. Tiles with this filter win over general ones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Filters")
	TArray<ELevelRoomKind> RoomKinds;

	/** Chamfers: only of this height in layers; 0 = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Filters", meta = (ClampMin = 0, ClampMax = 2))
	int32 Layers = 0;

#if WITH_EDITOR
	/** LevelTileValidation::CheckInWorld in a preview world (LevelTiles R6). */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

// A level tile prefab with a semantic role (LevelTiles R1).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelTile.generated.h"

/** Semantic role shared by the tile set, room builder, and prefab actor. */
UENUM(BlueprintType)
enum class ELevelTileRole : uint8
{
	Floor,
	Wall,
	Doorway,
	Cover,
	Pillar,
	/** A chamfer cutting one corner of a corridor cell (ELevelChamferKind::Corner): placed unscaled (ChamferKinds R2). */
	ChamferCorner,
	/** Half a cut of two corners (ELevelChamferKind::Half): placed unscaled (ChamferKinds R2). */
	ChamferHalf,
	/** A room core (ULevelCoreTile): a multi-cell structure a room's role picks (LevelGenerationRules B1). */
	Core,
	/** A floor prop on an arena cell enemies appear from (a hatch, a portal); carries spawn points (LevelGenerationRules B4a). */
	SpawnPoint,
	/** A prop on a reward's cell (a podium, an altar, a safe) whose reward point gives the reward out when activated (B4a, BiomeSettings R17). */
	RewardPoint,
	/** Connections between layers: the stairs of corridors, the ramps of arenas. */
	Elevator,
	/** Location transition actor, used by elevator tile sets. */
	Exit,
	/** A door in a doorway (an ALevelDoor), of every set; an arena's door wins over its neighbour's. */
	Door,
	/** The cab of an elevator shaft (an ALevelElevatorCab), used by elevator tile sets. */
	ElevatorCab,
	/** A shop with slots for its offers, one per shop room; used by shop tile sets (TileActor R13). */
	Shop,
	/** A rigid multi-tile structure (ULevelStructureTile): parts standing on the cells of its template (CoreEditor R5). */
	Structure,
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

#if WITH_EDITOR
	/** LevelTileValidation::CheckInWorld in a preview world (LevelTiles R6). */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

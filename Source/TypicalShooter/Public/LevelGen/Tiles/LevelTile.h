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
	Chamfer,
	/** A room core (ULevelCoreTile): a multi-cell structure a room's role picks (LevelGenerationRules B1). */
	Core,
	/** A floor prop on an arena cell enemies appear from (a hatch, a portal); carries spawn points (LevelGenerationRules B4a). */
	SpawnPoint,
	/** A prop on a reward's cell the reward container stands on (a podium, an altar, a safe); carries a reward point (B4a). */
	RewardPoint,
	/** Ramp and lift connections between room layers. */
	Elevator,
	/** Location transition actor, used by elevator tile sets. */
	Exit,
	/** A door in a doorway (an ALevelDoor), of every set; an arena's door wins over its neighbour's. */
	Door,
	/** The platform of a lift shaft (an ALevelLift), used by corridor tile sets. */
	Lift,
	/** The cab of an elevator shaft (an ALevelElevatorCab), used by elevator tile sets. */
	ElevatorCab,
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

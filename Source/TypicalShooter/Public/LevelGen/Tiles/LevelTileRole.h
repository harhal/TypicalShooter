// What a level tile is in a level (LevelTiles R1): named by its actor, grouped by in tile sets.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileRole.generated.h"

/** Semantic role shared by the tile set, room builder, and prefab actor. */
UENUM(BlueprintType)
enum class ELevelTileRole : uint8
{
	Floor,
	Wall,
	Cover,
	Pillar,
	/** A chamfer cutting one corner of a corridor cell (ELevelChamferKind::Corner): placed unscaled (ChamferKinds R2). */
	ChamferCorner,
	/** Half a cut of two corners (ELevelChamferKind::Half): placed unscaled (ChamferKinds R2). */
	ChamferHalf,
	/** A room core (ALevelCoreTileActor): a multi-cell structure a room's role picks (LevelGenerationRules B1). */
	Core,
	/** A floor prop on an arena cell enemies appear from (a hatch, a portal); carries spawn points (LevelGenerationRules B4a). */
	SpawnPoint,
	/** A prop on a reward's cell (a podium, an altar, a safe) whose reward point gives the reward out when activated (B4a, BiomeSettings R17). */
	RewardPoint,
	/** Connections between layers: the stairs of corridors, the ramps of arenas. */
	Elevator,
	/** Location transition actor, used by elevator tile sets. */
	Exit,
	/** A door with the wall around its opening (an ALevelDoor), of every set; an arena's door wins over its neighbour's. */
	Door,
	/** The cab of an elevator shaft (an ALevelElevatorCab), used by elevator tile sets. */
	ElevatorCab,
	/** A shop with slots for its offers, one per shop room; used by shop tile sets (TileActor R13). */
	Shop,
	/** A rigid multi-tile structure (ALevelStructureTileActor): parts standing on the cells of its template (CoreEditor R5). */
	Structure,
};

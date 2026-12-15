// Room style (BiomeSettings R6): what a room is built from — its tiles, an optional core, materials laid over the
// level's theme, the enemies of its fight. A reward room uses it as it is; arenas, the shop, elevators and corridors use
// subclasses with their own actors.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelRoomStyle.generated.h"

class UMaterialInterface;
class ULevelCoreTile;
class ULevelEncounter;
class ULevelTileSet;

/** A material that replaces the materials of a tile role's pieces in a room (meshes without LevelTheme.Keep). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelMaterialOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	ELevelTileRole Role = ELevelTileRole::Floor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<UMaterialInterface> Material;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelRoomStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Every piece of the room, its decor, pillars, wall niches, point tiles and cores (LevelTiles R3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<const ULevelTileSet> TileSet;

	/** The room is built around this core; none = no core (BiomeSettings R7). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<const ULevelCoreTile> Core;

	/** Materials replacing the theme's on the pieces of a role. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FLevelMaterialOverride> MaterialOverrides;

	/** The enemies of the room's fight; none = no fight of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<const ULevelEncounter> Encounter;

	/** The override for Role; null if none. */
	const FLevelMaterialOverride* FindMaterialOverride(ELevelTileRole Role) const;
};

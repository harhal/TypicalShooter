// Room style (BiomeSettings R6): what a room is built from — its tiles (cores included), materials laid over the
// level's theme, the enemies of its fight. A reward room uses it as it is; arenas, the shop, elevators and corridors use
// subclasses with their own actors.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Rooms/LevelRoomHeight.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelRoomStyle.generated.h"

class UMaterialInterface;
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
	/** Every piece of the room by role, point tiles and its optional cores (Core role, weighted; LevelTiles R3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<const ULevelTileSet> TileSet;

	/** Materials replacing the theme's on the pieces of a role. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FLevelMaterialOverride> MaterialOverrides;

	/** How high the room stands (BiomeSettings R10a); the plan raises big arenas only, where the layer above is free. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	ELevelRoomHeight Height = ELevelRoomHeight::OneLayer;

	/** The enemies of the room's fight; none = no fight of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<const ULevelEncounter> Encounter;

	/** The override for Role; null if none. */
	const FLevelMaterialOverride* FindMaterialOverride(ELevelTileRole Role) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

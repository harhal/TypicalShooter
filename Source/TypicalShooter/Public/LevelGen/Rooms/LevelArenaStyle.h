// Arena style (Run R12-R14): what an arena fights with — its encounter (ULevelEncounter, BiomeSettings R6a).
// Its visual theme is blended over the biome's in the arena (R16), its decor stands along the arena's walls (R14).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "LevelArenaStyle.generated.h"

class ULevelEncounter;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelArenaStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The enemies of the room's fight; none = no fight of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<const ULevelEncounter> Encounter;

	/** Blended over the biome's theme on the arena's pieces; its light tint colours the arena's own light (R16, R17). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLevelVisualTheme Theme;

	/** Tiles of the arena's pieces, decor and pillars over the biome's set; a role it lacks comes from the biome
	 *  (PuzzleSlots R5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<const class ULevelTileSet> TileSet;

	/** A shared tile style used instead of Theme (LevelTiles R4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<const class ULevelTileStyle> TileStyle;

	/** TileStyle's theme if set, else Theme. */
	const FLevelVisualTheme& GetTheme() const;

	/** Decor tiles (TileSet's, else the biome's) by the walls of the arena's cells (never at doorways), facing the wall:
	 *  MinDecorPerCell-MaxDecorPerCell per cell, at most one per wall (PuzzleSlots R4). */
	/** Share of the arena's walls built as wall niche tiles (no decor in front of them) (PuzzleSlots R6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = 0, ClampMax = 1))
	float WallNicheChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = 0))
	int32 MinDecorPerCell = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = 0))
	int32 MaxDecorPerCell = 2;

	/** How far the arena's colours move from the biome's towards the style's (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = 0, ClampMax = 1))
	float BlendWeight = 0.5f;

	/** Looks of the destructible puzzle trigger in this arena; empty = the biome's (PuzzleSlots R11). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TArray<FArenaDestructibleVariant> DestructibleVariants;
};

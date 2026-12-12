// Arena style (Run R12-R14): what an arena fights with — a pool of enemies bought with a level-dependent wave budget.
// Its visual theme is blended over the biome's in the arena (R16), its decor stands along the arena's walls (R14).

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "LevelArenaStyle.generated.h"

class AEnemyCharacter;

/** An enemy an arena style can field. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaEnemy
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** Share of the wave budget one such enemy takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = 0.1))
	float Cost = 1.f;

	/** Available from this level on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = 1, ClampMax = 100))
	int32 MinLevel = 1;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelArenaStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	ULevelArenaStyle();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TArray<FLevelArenaEnemy> Enemies;

	/** A fight has MinWaves-MaxWaves waves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 MinWaves = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 MaxWaves = 3;

	/** X = level, Y = budget of one wave (sum of enemy costs). Empty curve = 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	FRuntimeFloatCurve WaveBudget;

	/** A wave never has more enemies than this, whatever the budget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 MaxEnemiesPerWave = 12;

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

	float GetWaveBudget(int32 Level) const;
};

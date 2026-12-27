// A run: a fixed sequence of levels, each with its possible biomes and its level (Run R1).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RunDefinition.generated.h"

class AEnemyCharacter;
class ULevelBiome;
class ULevelLayoutProfile;
class UStoryChapter;

/** A biome a run level can have, with its weight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FRunBiomeEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<const ULevelBiome> Biome;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** The first of the run's chapters that has this biome; none = always there (ChapterEnding R6a). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<const UStoryChapter> FromChapter;
};

/** One level of a run. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FRunLevel
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TArray<FRunBiomeEntry> Biomes;

	/** Loot and enemy level (1-100). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = 1, ClampMax = 100))
	int32 Level = 1;

	/** The boss on its boss arena, whichever biome it gets; required (ChapterEnding R1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TSoftClassPtr<AEnemyCharacter> BossClass;

	/** The level's shape: counts, sizes, chances, puzzles (BiomeSettings R12). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<const ULevelLayoutProfile> LayoutProfile;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API URunDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The run's levels in order; the run ends after the last one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TArray<FRunLevel> Levels;

	/** The story's chapters in order; the current one sets the last level's boss and the ending (ChapterEnding R5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TArray<TObjectPtr<const UStoryChapter>> Chapters;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

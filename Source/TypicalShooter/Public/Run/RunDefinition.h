// A run: a fixed sequence of levels, each with its possible biomes and its level (Run R1).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RunDefinition.generated.h"

class AEnemyCharacter;
class ULevelBiome;
class ULevelLayoutProfile;

/** A biome a run level can have, with its weight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FRunBiomeEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<const ULevelBiome> Biome;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = 0))
	float Weight = 1.f;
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

	/** After the last level, if it has a biome (RunBiomes R10): every exit of the last level leads here; its layout
	 *  profile should be a finale one (FLevelRoomsParams::bFinale); its boss won completes the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	FRunLevel Finale;

	bool HasFinale() const { return !Finale.Biomes.IsEmpty(); }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

// Biome: what a level is built from (LevelGeneration R3): tile templates, edge pieces, enemy waves; loot comes later.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelBiome.generated.h"

class ULevelEdgeSet;
class ULevelTileTemplate;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBiome : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Shown on exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FText DisplayName;

	/** Should contain a universal tile (flat, open on all faces): see the template set validator. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TArray<TObjectPtr<const ULevelTileTemplate>> Templates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelEdgeSet> EdgeSet;

	/** Waves of a level, played once; all cleared = the exits open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TArray<FEnemyWave> Waves;

	TArray<const ULevelTileTemplate*> GetTemplates() const;
};

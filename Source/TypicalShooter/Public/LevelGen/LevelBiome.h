// Biome: the tile templates and edge pieces a level is built from (LevelGeneration R3); waves and loot come later.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelBiome.generated.h"

class ULevelEdgeSet;
class ULevelTileTemplate;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBiome : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Should contain a universal tile (flat, open on all faces): see the template set validator. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TArray<TObjectPtr<const ULevelTileTemplate>> Templates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelEdgeSet> EdgeSet;

	TArray<const ULevelTileTemplate*> GetTemplates() const;
};

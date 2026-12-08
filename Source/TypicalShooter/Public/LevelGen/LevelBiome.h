// Biome: what a level is built from (LevelGeneration R3): tile templates, edge pieces, enemy waves; loot comes later.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"
#include "LevelBiome.generated.h"

class AItemsContainer;
class ULevelEdgeSet;
class ULootTable;
class ULevelTileTemplate;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBiome : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Shown on exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FText DisplayName;

	/** Colour of the signs over exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLinearColor SignColor = FLinearColor(1.f, 0.75f, 0.2f);

	/** Should contain a universal tile (flat, open on all faces): see the template set validator. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TArray<TObjectPtr<const ULevelTileTemplate>> Templates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelEdgeSet> EdgeSet;

	/** Waves of a level, played once; all cleared = the exits open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TArray<FEnemyWave> Waves;

	/** Loot of the level's containers (reward containers use the level's reward table instead, if it has one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULootTable> LootTable;

	/** Level of the containers' loot (difficulty does not grow with the run depth yet). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	/** Container spawned on container tiles; none = AItemsContainer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TSoftClassPtr<AItemsContainer> ContainerClass;

	/** Layered levels (ALevelRoomsBuilder): pieces, doors, arena waves, boss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLevelRoomsBiome Rooms;

	/** Look of the level's pieces and the tint of its directional light (Run R15, R17). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLevelVisualTheme Theme;

	TArray<const ULevelTileTemplate*> GetTemplates() const;
};

// Biome: what a level is built from: room pieces, arena styles and waves, loot, look (LevelRooms, Run).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"
#include "LevelBiome.generated.h"

class AItemsContainer;
class ULootTable;
class ULevelTileStyle;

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

	/** Loot of the level's reward containers and shop items (the level's reward table overrides it, if it has one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULootTable> LootTable;

	/** Loot level outside a run (in a run the run level decides). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	/** Reward container class; none = AItemsContainer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TSoftClassPtr<AItemsContainer> ContainerClass;

	/** Layered levels (ALevelRoomsBuilder): pieces, doors, arena waves, boss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLevelRoomsBiome Rooms;

	/** Look of the level's pieces and the tint of its directional light (Run R15, R17); Style replaces it if set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLevelVisualTheme Theme;

	/** A shared tile style used instead of Theme (LevelTiles R4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelTileStyle> Style;

	/** Style's theme if set, else Theme. */
	const FLevelVisualTheme& GetTheme() const;
};

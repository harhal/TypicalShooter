// Biome (BiomeSettings R1): what a level is — its name and icon on the exits leading to it, its loot, its theme and the
// styles of its rooms (LevelRooms, Run).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Rooms/LevelBiomeRooms.h"
#include "LevelBiome.generated.h"

class ULevelTheme;
class ULevelTier;
class ULootTable;
class UTexture2D;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBiome : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The tier it belongs to, required: its boss waits on the biome's boss arena (BossArena R6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelTier> Tier;

	/** Shown on exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FText DisplayName;

	/** Shown on the signs over exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<UTexture2D> Icon;

	/** Loot of the level's reward containers and shop items. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULootTable> LootTable;

	/** The look of the whole level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelTheme> Theme;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLevelBiomeRooms Rooms;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

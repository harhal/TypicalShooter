// Biome (BiomeSettings R1): what a level is — its name and icon on the exits leading to it, its loot, its theme and the
// styles of its rooms (LevelRooms, Run).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Rooms/LevelBiomeRooms.h"
#include "LevelBiome.generated.h"

class ULevelTheme;
class ULevelRewardContainers;
class ULootTable;
class UTexture2D;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBiome : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Shown on exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FText DisplayName;

	/** Shown on the signs over exits leading to this biome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<UTexture2D> Icon;

	/** The containers its rewards come in, by place (LootGeneration R13). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelRewardContainers> RewardContainers;

	/** The item its shop sells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULootTable> ShopLootTable;

	/** The look of the whole level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<const ULevelTheme> Theme;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FLevelBiomeRooms Rooms;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

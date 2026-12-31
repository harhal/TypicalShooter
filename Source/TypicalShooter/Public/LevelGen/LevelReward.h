// A level's reward: what is in it and its container (BiomeSettings R17). Given out by a reward point or an exit tile.

#pragma once

#include "CoreMinimal.h"
#include "LevelReward.generated.h"

class AItemsContainer;

/** What a reward point or an exit gives out when its event comes. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRewardSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	TSoftClassPtr<AItemsContainer> ContainerClass;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 Level = 1;

	/** Rarity rank (index into the loot table's rarities). */
	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 Rarity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 Seed = 1;
};

namespace LevelRewards
{
	/** Server: the reward's container; nullptr without a class. */
	TYPICALSHOOTER_API AItemsContainer* SpawnContainer(AActor& Owner, const FTransform& Transform, const FLevelRewardSettings& Settings);
}

// A level's reward: what is in it and its container (BiomeSettings R17). Given out by a reward point or an exit tile.

#pragma once

#include "CoreMinimal.h"
#include "LevelReward.generated.h"

class AItemsContainer;
class ULootTable;

/** What a reward point or an exit gives out when its event comes. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRewardSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	TObjectPtr<const ULootTable> LootTable;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 Level = 1;

	/** Rarity rank (index into the loot table's rarities). */
	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 Rarity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 Seed = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	FText DisplayName;
};

namespace LevelRewards
{
	/** The grey default of the container classes below. */
	TYPICALSHOOTER_API TSoftClassPtr<AItemsContainer> GetDefaultContainerClass();

	/** Server: the reward's container; nullptr without a class. */
	TYPICALSHOOTER_API AItemsContainer* SpawnContainer(AActor& Owner, const TSoftClassPtr<AItemsContainer>& Class, const FTransform& Transform,
		const FLevelRewardSettings& Settings);
}

// Modifiers an item can get, for the rarity slots to pick from (LootGeneration R4).

#pragma once

#include "CoreMinimal.h"
#include "LootModifierPool.generated.h"

class ULootModifier;

/** A modifier the item can get, with its pick weight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootModifierEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<const ULootModifier> Modifier = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = 0))
	float Weight = 1.f;
};

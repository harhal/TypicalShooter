// The count of the bench in words: every number of an item with its parts (ItemUpgrades R32).

#pragma once

#include "CoreMinimal.h"

class UItemBench;

struct FItemBenchLine
{
	FText Property;
	FText Value;
	/** "Own 10 · Rockets +5"; empty if the number is only the item's own. */
	FText Parts;
};

namespace ItemBenchText
{
	/** Name of the item at a node of the bench's build. */
	TYPICALSHOOTEREDITOR_API FText GetName(const UItemBench& Bench, int32 Node);
	/** Numbers in the order of the project settings. */
	TYPICALSHOOTEREDITOR_API TArray<FItemBenchLine> GetLines(const UItemBench& Bench, int32 Node);
	/** Traits by the leaves of their tags; empty without traits. */
	TYPICALSHOOTEREDITOR_API FText GetTraits(const UItemBench& Bench, int32 Node);
}

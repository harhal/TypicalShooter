// Junk (LevelStructures R7, LootGeneration R18): what a shop takes for its goods. One item = one unit. The junk items are
// UItemDefinition assets (UGameItemSettings::Junk, GameItems::MakeJunk); their kinds are tags of the item (ItemTags).

#pragma once

#include "CoreMinimal.h"
#include "Items/JunkKinds.h"

namespace JunkItems
{
	/** As a price writes it. */
	TYPICALSHOOTER_API FText GetKindName(const FGameplayTag& Kind);
}

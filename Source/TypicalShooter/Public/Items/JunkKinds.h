// How often the kinds of junk are found and asked for (LootGeneration R18): the odds loot and shop prices pick a kind by.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

struct FJunkKindOdds
{
	/** Tag of its items (ItemTags). */
	FGameplayTag Kind;
	float Weight = 1.f;
	/** At most one in a price and never alone in it: a battery, a soul. */
	bool bRare = false;
};

namespace JunkKinds
{
	/** Index into Kinds by weight, of the allowed ones; INDEX_NONE if there are none. One roll of Random. */
	int32 PickIndex(TConstArrayView<FJunkKindOdds> Kinds, FRandomStream& Random, TFunctionRef<bool(const FJunkKindOdds&)> IsAllowed);
}

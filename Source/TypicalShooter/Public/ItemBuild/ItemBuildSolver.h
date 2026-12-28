// What a tree of upgrades makes of its items' numbers and traits (ItemUpgrades R10-R14). A pure function: the game, the item
// editor's bench and the balance lab all count with it.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemBuild/ItemUpgradeTree.h"

class UItemBuildSettings;

/** An item's final numbers and traits. */
struct TYPICALSHOOTER_API FItemBuildValues
{
	TMap<FGameplayTag, float> Properties;
	FGameplayTagContainer Traits;

	/** 0 for a property the item has not. */
	float Get(const FGameplayTag& Property) const { return Properties.FindRef(Property); }
	bool HasTrait(const FGameplayTag& Trait) const { return Traits.HasTagExact(Trait); }
};

namespace ItemBuildSolver
{
	/** Parallel to Nodes (ItemUpgradeTree::Build of the same Items). Conditions look at the numbers made by the unconditional
	 *  contributions only, so the order of items does not matter (R14). */
	TYPICALSHOOTER_API TArray<FItemBuildValues> Solve(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes,
		const UItemBuildSettings& Settings);
}

// What a tree of upgrades makes of its items' numbers and traits (ItemUpgrades R10-R14). A pure function: the game, the item
// editor's bench and the balance lab all count with it.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemBuild/ItemBehavior.h"
#include "ItemBuild/ItemUpgradeTree.h"
#include "StructUtils/InstancedStruct.h"

class UItemBuildSettings;

/** An item's final numbers and traits. */
struct TYPICALSHOOTER_API FItemBuildValues
{
	TMap<FGameplayTag, float> Properties;
	FGameplayTagContainer Traits;
	/** At most one of a kind. */
	TArray<TInstancedStruct<FItemBehavior>> Replacements;

	/** 0 for a property the item has not. */
	float Get(const FGameplayTag& Property) const { return Properties.FindRef(Property); }
	bool HasTrait(const FGameplayTag& Trait) const { return Traits.HasTagExact(Trait); }

	/** The behaviour T that replaces the item's own; null if nothing does. */
	template <typename T>
	const T* FindReplacement() const
	{
		const TInstancedStruct<FItemBehavior>* Found = Replacements.FindByPredicate([](const TInstancedStruct<FItemBehavior>& Each)
		{
			return Each.GetScriptStruct() == T::StaticStruct();
		});
		return Found ? Found->GetPtr<T>() : nullptr;
	}
};

/** What a slot itself gives the item working in it and every weapon linked to it (ItemUpgrades R46). */
struct FItemSupply
{
	FGameplayTag Property;
	float Value = 0.f;
};

namespace ItemBuildSolver
{
	/** Parallel to Nodes (ItemUpgradeTree::Build of the same Items). Conditions look at the numbers made by the unconditional
	 *  contributions only, so the order of items does not matter (R14). Supply counts as an own number of the root and
	 *  of the weapons at weapon ports, if they have such a property. */
	TYPICALSHOOTER_API TArray<FItemBuildValues> Solve(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes,
		const UItemBuildSettings& Settings, const FItemSupply& Supply = FItemSupply());
}

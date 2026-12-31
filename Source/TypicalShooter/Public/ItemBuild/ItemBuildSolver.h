// What a tree of upgrades makes of its items' numbers and traits (ItemUpgrades R10-R14). A pure function: the game, the item
// editor's bench and the balance lab all count with it.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemBuild/ItemBehavior.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemUpgradeTree.h"
#include "StructUtils/InstancedStruct.h"

class UItemBuildSettings;

enum class EItemValueSource : uint8
{
	/** The item's own number. */
	Own,
	/** The slot's supply. */
	Slot,
	/** The base the item upgrades, through a port that gives. */
	Base,
	Upgrade,
	/** The item's own rule. */
	Rule,
	/** The part cut off or added by the property's limits. */
	Limit
};

/** One part of an item's final number (ItemUpgrades R32, R39). */
struct FItemValuePart
{
	EItemValueSource Source = EItemValueSource::Own;
	/** Node of the giving upgrade or base. */
	int32 Node = INDEX_NONE;
	EItemContributionKind Kind = EItemContributionKind::Add;
	float Value = 0.f;
};

/** An item's final numbers and traits. */
struct TYPICALSHOOTER_API FItemBuildValues
{
	TMap<FGameplayTag, float> Properties;
	/** Where the numbers come from: the sum of the added parts, raised by the shares, then the limit. Zero parts are left out. */
	TMap<FGameplayTag, TArray<FItemValuePart>> Parts;
	FGameplayTagContainer Traits;
	/** The numbers conditions are checked against: made by the unconditional contributions only (R14). */
	TMap<FGameplayTag, float> Checked;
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
	/** False for a property that is not there. */
	TYPICALSHOOTER_API bool IsMet(const FItemCondition& Condition, const TMap<FGameplayTag, float>& Checked);

	/** Parallel to Nodes (ItemUpgradeTree::Build of the same Items). Conditions look at the numbers made by the unconditional
	 *  contributions only, so the order of items does not matter (R14). Supply counts as an own number of the root and
	 *  of the weapons at weapon ports, if they have such a property. */
	TYPICALSHOOTER_API TArray<FItemBuildValues> Solve(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes,
		const UItemBuildSettings& Settings, const FItemSupply& Supply = FItemSupply());
}

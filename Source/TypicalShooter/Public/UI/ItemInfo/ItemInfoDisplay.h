// What the item panel says about an item's place in the builds: roles, numbers with their parts, what it gives under conditions
// (ItemUpgrades R39). Texts only, no widgets.

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemInfo/ItemCompare.h"

class UInventoryItem;
class UItemBuildComponent;

/** A tag of the item in words: a role, a kind, what an output takes. */
struct FItemInfoTag
{
	FText Name;
	FLinearColor Color = FLinearColor::White;
};

struct FItemInfoNumber
{
	FText Name;
	FText Value;
	/** Empty for a number nothing has changed. */
	FText Parts;
};

/** What the item gives while its conditions hold. */
struct FItemInfoGain
{
	FText Gives;
	/** The conditions with the present numbers. */
	FText Needs;
	/** Given right now. */
	bool bWorks = false;
};

struct FItemInfoDisplay
{
	TArray<FItemInfoTag> Roles;
	/** What the item is: junk, chrome, a soul. */
	TArray<FItemInfoTag> Kinds;
	/** What the outputs take, each once. */
	TArray<FItemInfoTag> Ports;
	/** What it can do besides the numbers, with the upgrades it has now. */
	TArray<FText> Traits;
	TArray<FItemInfoNumber> Numbers;
	TArray<FItemInfoGain> Gains;
	/** What the bases get while the item is carried over a cell; shown instead of its own numbers (R39a). Not filled by Build. */
	TArray<FItemCompareBase> Compared;
};

namespace ItemInfoDisplay
{
	/** Builds = of the item's inventory; null for a container. An item in no build is described by its own numbers, one used several
	 *  times by its first use. Left out: numbers that are 0 with no parts, minor ones (FItemPropertyInfo) nothing has changed. */
	TYPICALSHOOTER_API FItemInfoDisplay Build(const UInventoryItem& Item, const UItemBuildComponent* Builds);
}

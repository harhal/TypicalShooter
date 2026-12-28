// Which items upgrade which: from a base, through its ports, to the items at them and on (ItemUpgrades R6-R8). A pure function
// of the placed items; they are referred to by their index in the input.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"

struct FItemBuild_ItemFragment;
struct FItemPort;

/** A placed item; Build must outlive the tree, null for an item that is no part of any build. */
struct FItemBuildPlacement
{
	FHhAxialCoord Location;
	/** Clockwise 60-degree steps. */
	int32 Rotation = 0;
	const FItemBuild_ItemFragment* Build = nullptr;
};

/** One use of an item. An item upgrading two bases of the tree is in it twice (R8). */
struct FItemUpgradeNode
{
	/** Index of the placed item. */
	int32 Item = INDEX_NONE;
	/** Node of the base it upgrades; none for the root. */
	int32 Parent = INDEX_NONE;
	/** The base's port it lies at; null for the root. */
	const FItemPort* Port = nullptr;
};

namespace ItemUpgradeTree
{
	/** The root first, every base before its upgrades, the upgrades of one base clockwise from its right face. MaxDepth = the
	 *  longest chain of upgrades (R7). Empty if Root is no part of a build. Of two items
	 *  in one cell (a slot's built-in base and the one lying there) the others see the first. */
	TYPICALSHOOTER_API TArray<FItemUpgradeNode> Build(TConstArrayView<FItemBuildPlacement> Items, int32 Root, int32 MaxDepth);
}

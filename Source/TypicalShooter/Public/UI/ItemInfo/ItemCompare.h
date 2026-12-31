// How a move of an item would change the numbers of the bases in the slots (ItemUpgrades R39a). Texts only, no widgets.

#pragma once

#include "CoreMinimal.h"

struct FInventoryMove;
struct FItemSlotBuild;

struct FItemCompareRow
{
	FText Name;
	/** "10 > 15". */
	FText Change;
};

/** One slot whose base gets other numbers. */
struct FItemCompareBase
{
	/** Both names if another item becomes the base. */
	FText Name;
	TArray<FItemCompareRow> Rows;
};

namespace ItemCompare
{
	/** By slot; only what differs as written. Minor numbers (FItemPropertyInfo) count only while the base stays the same. */
	TYPICALSHOOTER_API TArray<FItemCompareBase> Compare(TConstArrayView<FItemSlotBuild> Before, TConstArrayView<FItemSlotBuild> After);
	/** Empty if the move changes no base. */
	TYPICALSHOOTER_API TArray<FItemCompareBase> Preview(const FInventoryMove& Move);
}

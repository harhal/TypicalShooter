// Stacks in inventories (LootGeneration R20): equal items share a cell up to their FStack_ItemFragment::MaxCount.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"

class UInventoryComponent;
class UInventoryItem;
struct FInventoryItemManifest;

namespace InventoryStacks
{
	/** Where the units of an item go. */
	struct FPlan
	{
		/** Stacks with room, then a free cell if they do not take it all. */
		TArray<FHhAxialCoord> Locations;
		/** Units without a place. */
		int32 Left = 0;
	};

	/** Cells of Target that take Item (which may be outside of it), in spiral order. */
	TYPICALSHOOTER_API FPlan Plan(const UInventoryComponent& Target, const UInventoryItem& Item);

	/** Server. As many units of Item (in Source) as fit go into the stack Into (in any inventory); the rest stays. False if it is full. */
	bool Merge(UInventoryComponent& Source, UInventoryItem& Item, UInventoryItem& Into);

	/** Server. A new unit into a stack with room, else into a free cell; null if there is no place. */
	TYPICALSHOOTER_API UInventoryItem* Add(UInventoryComponent& Inventory, const FInventoryItemManifest& Manifest);

	/** Server. One unit less; the last one removes the item. */
	TYPICALSHOOTER_API void RemoveUnit(UInventoryComponent& Inventory, UInventoryItem& Item);
}

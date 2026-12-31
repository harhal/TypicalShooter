// Items lying at a base's ports for a resource (ItemUpgrades R54): not upgrades, they wait there for the base's ability to absorb them.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "HhAxialCoord.h"

class UInventoryComponent;
class UInventoryItem;

namespace ItemResources
{
	/** The item at the first port of Base for Resource that holds one, clockwise from the right face; null if none does. Base lies at
	 *  Location, a built-in item in the cell of its slot. */
	UInventoryItem* Find(const UInventoryComponent& Inventory, const UInventoryItem& Base, const FHhAxialCoord& Location, const FGameplayTag& Resource);
}

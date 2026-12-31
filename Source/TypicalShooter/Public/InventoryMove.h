// A move of an item that has not happened yet, and what it would leave where (UInventoryComponent::TransferItem without doing it).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"

class UInventoryComponent;
class UInventoryItem;

struct TYPICALSHOOTER_API FInventoryMove
{
	UInventoryItem* Item = nullptr;
	/** Where the item lies; Target may be the same one. */
	const UInventoryComponent* Source = nullptr;
	const UInventoryComponent* Target = nullptr;
	FHhAxialCoord Location;

	/** The items of Inventory after the move: an item lying at Location changes places with the moved one or takes it into its stack.
	 *  As they are for a cell that can't be used. */
	TArray<TPair<UInventoryItem*, FHhAxialCoord>> GetLayoutAfter(const UInventoryComponent& Inventory) const;
};

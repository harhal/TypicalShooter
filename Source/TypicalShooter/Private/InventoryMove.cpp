#include "InventoryMove.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"

TArray<TPair<UInventoryItem*, FHhAxialCoord>> FInventoryMove::GetLayoutAfter(const UInventoryComponent& Inventory) const
{
	using FPlaced = TPair<UInventoryItem*, FHhAxialCoord>;
	TArray<FPlaced> Layout = Inventory.GetPlacedItems();
	UInventoryItem* Occupant = Target->GetItemAt(Location);
	const TOptional<FHhAxialCoord> From = Source->GetItemLocation(Item);
	if (!From || Occupant == Item || !Target->IsLocationInBounds(Location))
	{
		return Layout;
	}
	const bool bStacks = Occupant && Occupant->CanStackWith(*Item);
	if (bStacks && Occupant->GetItemCount() + Item->GetItemCount() > Occupant->GetMaxItemCount())
	{
		return Layout; // a part of the stack stays where it was
	}
	Layout.RemoveAll([this, Occupant, bStacks](const FPlaced& Placed) { return Placed.Key == Item || (Placed.Key == Occupant && !bStacks); });
	if (bStacks)
	{
		return Layout;
	}
	if (&Inventory == Target)
	{
		Layout.Add({ Item, Location });
	}
	if (&Inventory == Source && Occupant)
	{
		Layout.Add({ Occupant, *From });
	}
	return Layout;
}

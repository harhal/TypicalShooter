#include "InventoryStacks.h"

#include "HhGridFunctions.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"

InventoryStacks::FPlan InventoryStacks::Plan(const UInventoryComponent& Target, const UInventoryItem& Item)
{
	FPlan Result;
	Result.Left = Item.GetItemCount();
	const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(Target.GetGridRadius());
	for (int32 Index = 0; Index < NumCells && Result.Left > 0; ++Index)
	{
		const FHhAxialCoord Location = UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index);
		const UInventoryItem* Stack = Target.GetItemAt(Location);
		if (!Stack || Stack == &Item || !Target.IsLocationInBounds(Location) || !Stack->CanStackWith(Item))
		{
			continue;
		}
		if (const int32 Room = Stack->GetMaxItemCount() - Stack->GetItemCount(); Room > 0)
		{
			Result.Locations.Add(Location);
			Result.Left = FMath::Max(0, Result.Left - Room);
		}
	}
	if (const TOptional<FHhAxialCoord> Free = Result.Left > 0 ? Target.FindFreeLocation() : TOptional<FHhAxialCoord>())
	{
		Result.Locations.Add(*Free);
		Result.Left = 0;
	}
	return Result;
}

bool InventoryStacks::Merge(UInventoryComponent& Source, UInventoryItem& Item, UInventoryItem& Into)
{
	const int32 Units = FMath::Min(Item.GetItemCount(), Into.GetMaxItemCount() - Into.GetItemCount());
	if (Units <= 0)
	{
		return false;
	}
	// The source first: listeners of Into may act on it at once (a shop sells).
	if (Units == Item.GetItemCount())
	{
		Source.RemoveItem(&Item);
	}
	else
	{
		Item.SetItemCount(Item.GetItemCount() - Units);
	}
	Into.SetItemCount(Into.GetItemCount() + Units);
	return true;
}

UInventoryItem* InventoryStacks::Add(UInventoryComponent& Inventory, const FInventoryItemManifest& Manifest)
{
	UInventoryItem* Item = NewObject<UInventoryItem>(&Inventory);
	Item->SetItemManifest(Manifest);
	const FPlan Place = Plan(Inventory, *Item);
	if (Place.Locations.IsEmpty())
	{
		return nullptr;
	}
	if (UInventoryItem* Stack = Inventory.GetItemAt(Place.Locations[0]))
	{
		Stack->SetItemCount(Stack->GetItemCount() + 1);
		return Stack;
	}
	return Inventory.AddItem(Item, Place.Locations[0]) ? Item : nullptr;
}

void InventoryStacks::RemoveUnit(UInventoryComponent& Inventory, UInventoryItem& Item)
{
	if (Item.GetItemCount() > 1)
	{
		Item.SetItemCount(Item.GetItemCount() - 1);
		return;
	}
	Inventory.RemoveItem(&Item);
}

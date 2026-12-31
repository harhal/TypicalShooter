// SInventoryGrid: what the displays of the builds (ItemUpgrades R38) and of the power grid (LootGeneration R11) say about each item.

#include "UI/Slate/InventoryGrid.h"

#include "UI/ItemGrid/ItemPlacesLayer.h"
#include "UI/Slate/InventoryGridItem.h"

void SInventoryGrid::SetItemGrid(const FItemGridDisplay& Display)
{
	if (!(ItemGrid == Display))
	{
		ItemGrid = Display;
		ApplyCells();
		UpdatePlaces();
	}
}

void SInventoryGrid::UpdatePlaces()
{
	PlacesLayer->SetDisplay(ItemGrid, HexSize);
}

void SInventoryGrid::ApplyCells()
{
	for (const TPair<FGuid, TSharedRef<SInventoryGridItem>>& Pair : ItemWidgets)
	{
		const TOptional<FHhAxialCoord> Location = GetSlotLocation(Pair.Key);
		const FPowerCellDisplay* Cell = Location ? PowerGrid.FindCell(*Location) : nullptr;
		Pair.Value->SetUnderlay(Cell ? TOptional<FItemUnderlay>(FItemUnderlay{Cell->OpenFaces, Cell->bPowered}) : TOptional<FItemUnderlay>());
		const FItemCellDisplay* Shown = Location ? ItemGrid.FindCell(*Location) : nullptr;
		Pair.Value->SetCell(Shown && !Shown->bBuiltIn ? TOptional<FItemCellDisplay>(*Shown) : TOptional<FItemCellDisplay>());
	}
}

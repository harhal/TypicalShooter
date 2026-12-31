// SInventoryGrid: what is shown about each cell - highlights, the displays of the builds (ItemUpgrades R38) and of the power grid
// (LootGeneration R11).

#include "UI/Slate/InventoryGrid.h"

#include "InventoryItem.h"
#include "UI/ItemGrid/ItemArrowsLayer.h"
#include "UI/ItemGrid/ItemPlacesLayer.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/InventoryGridItem.h"

void SInventoryGrid::SetItemGrid(const FItemGridDisplay& Display)
{
	if (!(ItemGrid == Display))
	{
		ItemGrid = Display;
		ApplyCells();
		UpdateLayers();
		UpdateFits();
	}
}

void SInventoryGrid::UpdateLayers()
{
	PlacesLayer->SetDisplay(ItemGrid, HexSize);
	ArrowsLayer->SetDisplay(ItemGrid, HexSize);
}

void SInventoryGrid::SetCarriedItem(const UInventoryItem* Item)
{
	CarriedItem = Item;
	UpdateFits();
}

void SInventoryGrid::UpdateFits()
{
	const UInventoryItem* Item = CarriedItem.Get();
	Fits = Item ? ItemGridDisplay::FindFits(ItemGrid, *Item) : TArray<FHhAxialCoord>();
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

EInventoryCellHighlight SInventoryGrid::GetCellHighlight(const FHhAxialCoord& Location) const
{
	if (DropTargetCell == TOptional<FHhAxialCoord>(Location))
	{
		return EInventoryCellHighlight::DropTarget;
	}
	if (SelectedSlot.IsValid() && GetSlotLocation(SelectedSlot) == TOptional<FHhAxialCoord>(Location))
	{
		return EInventoryCellHighlight::Selected;
	}
	if (CursorCell == TOptional<FHhAxialCoord>(Location))
	{
		return EInventoryCellHighlight::Cursor;
	}
	if (HoveredCell == TOptional<FHhAxialCoord>(Location))
	{
		return EInventoryCellHighlight::Hovered;
	}
	return Fits.Contains(Location) ? EInventoryCellHighlight::Fits : EInventoryCellHighlight::None;
}

FLinearColor SInventoryGrid::GetCellFill(const FHhAxialCoord& Location) const
{
	switch (GetCellHighlight(Location))
	{
	case EInventoryCellHighlight::DropTarget:
		return DropTargetCellColor;
	case EInventoryCellHighlight::Selected:
		return SelectedCellColor;
	case EInventoryCellHighlight::Cursor:
		return CursorCellColor;
	case EInventoryCellHighlight::Hovered:
		return HoveredCellColor;
	case EInventoryCellHighlight::Fits:
		return HudColors::ForGrid().Fits;
	default:
		return IsInGrid(Location) ? HudColors::ForGrid().Open : FLinearColor::Transparent;
	}
}

void SInventoryGrid::SetHoveredCell(const TOptional<FHhAxialCoord>& Location)
{
	HoveredCell = Location.IsSet() && IsInGrid(Location.GetValue()) ? Location : TOptional<FHhAxialCoord>();
	TellPointedCell();

	const FGuid NewHoveredSlot = HoveredCell.IsSet() ? GetSlotAt(HoveredCell.GetValue()) : FGuid();
	if (NewHoveredSlot == HoveredSlot)
	{
		return;
	}
	HoveredSlot = NewHoveredSlot;
	if (UItemsContainer_Presenter* PinnedPresenter = Presenter.Get())
	{
		PinnedPresenter->HandleItemHovered(HoveredSlot);
	}
}

void SInventoryGrid::SetDropTargetCell(const TOptional<FHhAxialCoord>& Location)
{
	DropTargetCell = Location.IsSet() && IsInGrid(Location.GetValue()) ? Location : TOptional<FHhAxialCoord>();
	TellPointedCell();
}

void SInventoryGrid::SetSelectedSlot(const FGuid& SlotGuid)
{
	SelectedSlot = ItemWidgets.Contains(SlotGuid) ? SlotGuid : FGuid();
}

void SInventoryGrid::SetCursorCell(const TOptional<FHhAxialCoord>& Location)
{
	CursorCell = Location.IsSet() && IsInGrid(Location.GetValue()) ? Location : TOptional<FHhAxialCoord>();
}

void SInventoryGrid::TellPointedCell()
{
	const TOptional<FHhAxialCoord> Cell = DropTargetCell.IsSet() ? DropTargetCell : HoveredCell;
	if (UItemsContainer_Presenter* PinnedPresenter = Presenter.Get(); PinnedPresenter && Cell != PointedCell)
	{
		PointedCell = Cell;
		PinnedPresenter->HandleCellPointed(Cell);
	}
}

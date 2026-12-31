// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "HhAxialCoord.h"
#include "UI/ItemGrid/ItemGridDisplay.h"
#include "UI/ItemsContainer/ItemsContainerCaption.h"
#include "UI/ItemsContainer/ItemsContainer_View.h"
#include "UI/PowerGrid/PowerGridDisplay.h"
#include "UI/Slate/InventoryItemDragDrop.h"
#include "UI/Style/HudColors.h"
#include "Widgets/SCompoundWidget.h"

class SHhGridPanel;
class SInventoryGridItem;
class SItemArrowsLayer;
class SItemPlacesLayer;
class UInventoryItem;
class UItemsContainer_Presenter;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnContainerCaptionChanged, const FItemsContainerCaption&);

enum class EInventoryCellHighlight : uint8
{
	None,
	Hovered,
	Selected,
	DropTarget,
	/** Gamepad / keyboard cursor. */
	Cursor,
	/** The item being carried works there (ItemUpgrades R38). */
	Fits,
};

/**
 * Hex grid of inventory items (view side of UItemsContainer_Presenter): background cells for the whole grid radius,
 * item views on top. Handles hover, click and drag & drop itself and reports them to the presenter.
 */
class TYPICALSHOOTER_API SInventoryGrid : public SCompoundWidget, public IItemsContainer_View
{
public:
	SLATE_BEGIN_ARGS(SInventoryGrid)
		: _HexSize(0.f)
		, _FitToSize(false)
		, _GridRadius(1)
		, _CellBrush(nullptr)
		, _CellColor(HudColors::ForGrid().Cell)
		, _HoveredCellColor(HudColors::ForGrid().Hovered)
		, _SelectedCellColor(HudColors::ForGrid().Selected)
		, _DropTargetCellColor(HudColors::ForGrid().DropTarget)
		, _CursorCellColor(HudColors::ForGrid().Cursor)
	{ }
		/** 0 = UInventoryUISettings::DefaultHexSize. */
		SLATE_ARGUMENT(float, HexSize)
		/** Pick the hex size so that the whole grid fills the widget (InventoryGridFit), HexSize being the biggest one. */
		SLATE_ARGUMENT(bool, FitToSize)
		/** Radius shown until a presenter sets the model's one. */
		SLATE_ARGUMENT(int32, GridRadius)
		/** Brush of a background cell (a hex image / material); a plain box if null. Must outlive the widget. */
		SLATE_ARGUMENT(const FSlateBrush*, CellBrush)
		SLATE_ARGUMENT(FLinearColor, CellColor)
		SLATE_ARGUMENT(FLinearColor, HoveredCellColor)
		SLATE_ARGUMENT(FLinearColor, SelectedCellColor)
		SLATE_ARGUMENT(FLinearColor, DropTargetCellColor)
		SLATE_ARGUMENT(FLinearColor, CursorCellColor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// IItemsContainer_View
	virtual void SetPresenter(UItemsContainer_Presenter* InPresenter) override;
	virtual void SetGridRadius(int32 Radius, int32 MaxRadius, const TArray<FHhAxialCoord>& Closed = {}) override;
	virtual FGuid AddInventoryItem(UInventoryItem_Presenter* Item, const FHhAxialCoord& Location) override;
	virtual void MoveInventoryItem(const FGuid& SlotGuid, const FHhAxialCoord& Location) override;
	virtual void RemoveInventoryItem(const FGuid& SlotGuid) override;
	virtual void ClearInventoryItems() override;
	virtual void SetPowerGrid(const FPowerGridDisplay& Display) override;
	virtual void SetItemGrid(const FItemGridDisplay& Display) override;
	virtual void SetCaption(const FItemsContainerCaption& InCaption) override
	{
		if (!(Caption == InCaption))
		{
			Caption = InCaption;
			OnCaptionChanged.Broadcast(Caption);
		}
	}

	const FPowerGridDisplay& GetPowerGrid() const { return PowerGrid; }
	const FItemGridDisplay& GetItemGrid() const { return ItemGrid; }
	/** The item picked up or dragged, of any grid; null = none. */
	void SetCarriedItem(const UInventoryItem* Item);
	const SItemArrowsLayer& GetArrowsLayer() const { return *ArrowsLayer; }
	const SItemPlacesLayer& GetPlacesLayer() const { return *PlacesLayer; }
	/** The caption is drawn by whoever holds the grid (UInventoryGridWidget, over it): the grid's own geometry stays
	 *  the cells' for hit testing. */
	const FItemsContainerCaption& GetCaption() const { return Caption; }
	FOnContainerCaptionChanged OnCaptionChanged;
	int32 GetGridRadius() const { return GridRadius; }
	/** Rings drawn, the locked ones included. */
	int32 GetShownRadius() const { return ShownRadius; }
	/** Cells drawn, the locked ones included. */
	int32 GetNumCells() const { return NumCells; }
	/** The cell waits for a capacity upgrade: shown, but out of the grid for every action. */
	bool IsLockedCell(const FHhAxialCoord& Location) const;
	float GetHexSize() const { return HexSize; }
	void SetHexSize(float InHexSize);
	int32 GetNumItemViews() const { return ItemWidgets.Num(); }
	bool IsInGrid(const FHhAxialCoord& Location) const;

	/** Slot of the item view at Location, invalid if the cell is empty. */
	FGuid GetSlotAt(const FHhAxialCoord& Location) const;
	/** Item view at Location, null if the cell is empty. */
	TSharedPtr<const SInventoryGridItem> GetItemViewAt(const FHhAxialCoord& Location) const;

	/** Cell under a point in this widget's local space (the grid is centred in LocalSize). */
	FHhAxialCoord GetCoordAtLocalPosition(const FVector2D& LocalPosition, const FVector2D& LocalSize) const;

	// Input, also driven directly by tests.
	TOptional<FInventoryItemDragPayload> MakeDragPayload(const FHhAxialCoord& Location) const;
	/** Drops a dragged item at Location of this grid. Returns true if the presenter requested a transfer. */
	bool DropPayload(const FInventoryItemDragPayload& Payload, const FHhAxialCoord& Location);
	/** Unset = the cursor left the grid. */
	void SetHoveredCell(const TOptional<FHhAxialCoord>& Location);
	void ClickCell(const FHhAxialCoord& Location);
	void DoubleClickCell(const FHhAxialCoord& Location);
	void SetDropTargetCell(const TOptional<FHhAxialCoord>& Location);

	/** Item view drawn as selected (invalid guid = none). */
	void SetSelectedSlot(const FGuid& SlotGuid);

	/** Cell drawn as the gamepad / keyboard cursor (unset = no cursor in this grid). */
	void SetCursorCell(const TOptional<FHhAxialCoord>& Location);

	/** Hold-to-destroy indicator: the cell of the item in SlotGuid fills up (0 = none). */
	void SetDestroyProgress(const FGuid& SlotGuid, float Progress);
	float GetDestroyProgress() const { return DestroyProgress; }

	/** Fill behind the item: the highlight, else a faint one that tells open cells from locked ones. */
	FLinearColor GetCellFill(const FHhAxialCoord& Location) const;

	EInventoryCellHighlight GetCellHighlight(const FHhAxialCoord& Location) const;

	// SWidget
	virtual void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;
	virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;

private:
	void RebuildCells();
	FSlateColor GetFillColor(FHhAxialCoord Location) const { return GetCellFill(Location); }
	FHhAxialCoord GetCoordUnderCursor(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const;
	/** Power grid over the items: links, open faces, slot marks, power labels (R16). Returns the last layer used. */
	int32 PaintPowerGrid(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	int32 PaintLocks(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	int32 PaintDestroyProgress(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	TOptional<FHhAxialCoord> GetSlotLocation(const FGuid& SlotGuid) const;
	/** Pushes the ports of the items and the power grid cells' faces (LootGeneration R11) into the item views at their locations. */
	void ApplyCells();
	/** The layers draw in the cells of the present size. */
	void UpdateLayers();
	void UpdateFits();
	/** Reports a new cell under the mouse or the dragged item. */
	void TellPointedCell();

	TSharedPtr<SHhGridPanel> CellsPanel;
	TSharedPtr<SItemPlacesLayer> PlacesLayer;
	TSharedPtr<SItemArrowsLayer> ArrowsLayer;
	TSharedPtr<SHhGridPanel> ItemsPanel;

	/** Slots are owned by the panel; items are tracked by their widget. */
	TMap<FGuid, TSharedRef<SInventoryGridItem>> ItemWidgets;

	TWeakObjectPtr<UItemsContainer_Presenter> Presenter;

	float HexSize = 1.f;
	bool bFitToSize = false;
	float MaxHexSize = 0.f;
	int32 GridRadius = 1;
	/** Radius drawn; cells beyond GridRadius and ClosedCells are locked. */
	int32 ShownRadius = 1;
	TArray<FHhAxialCoord> ClosedCells;
	int32 NumCells = 0;

	const FSlateBrush* CellBrush = nullptr;
	/** Round fill drawn behind items for hover / selection / drop target. */
	FSlateRoundedBoxBrush HighlightBrush = FSlateRoundedBoxBrush(FLinearColor::White, 1.f);
	FLinearColor CellColor;
	FLinearColor HoveredCellColor;
	FLinearColor SelectedCellColor;
	FLinearColor DropTargetCellColor;
	FLinearColor CursorCellColor;

	TOptional<FHhAxialCoord> HoveredCell;
	FGuid HoveredSlot;
	FGuid SelectedSlot;
	FGuid DestroySlot;
	float DestroyProgress = 0.f;
	TOptional<FHhAxialCoord> DropTargetCell;
	TOptional<FHhAxialCoord> CursorCell;
	/** Cell the left mouse button went down on (click / drag source). */
	TOptional<FHhAxialCoord> PressedCell;

	/** Drawn over the items in OnPaint (power grid R16). */
	FPowerGridDisplay PowerGrid;
	FItemGridDisplay ItemGrid;
	TWeakObjectPtr<const UInventoryItem> CarriedItem;
	/** Cells where it works. */
	TArray<FHhAxialCoord> Fits;
	TOptional<FHhAxialCoord> PointedCell;
	FItemsContainerCaption Caption;
};

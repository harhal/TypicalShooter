// Dragging an item from one inventory grid to another.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Input/DragAndDrop.h"
#include "Styling/SlateBrush.h"

class UItemsContainer_Presenter;

/** What is being dragged: an item slot of some grid's presenter. */
struct FInventoryItemDragPayload
{
	TWeakObjectPtr<UItemsContainer_Presenter> SourcePresenter;
	FGuid SourceSlot;
	FHhAxialCoord SourceLocation;
};

/** Drag & drop operation carrying an inventory item between SInventoryGrids. */
class TYPICALSHOOTER_API FInventoryItemDragDropOp : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FInventoryItemDragDropOp, FDragDropOperation)

	static TSharedRef<FInventoryItemDragDropOp> New(const FInventoryItemDragPayload& InPayload, const FSlateBrush& InIcon, const FVector2D& InIconSize);

	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;
	/** Also comes when the drag is cancelled. */
	virtual void OnDrop(bool bDropWasHandled, const FPointerEvent& MouseEvent) override;

	FInventoryItemDragPayload Payload;

private:
	FSlateBrush Icon;
	FVector2D IconSize = FVector2D::ZeroVector;
};

// Drop target of the inventory screen that destroys the item dropped on it (InventoryUI R-S11). Only items the owner
// accepts (the player's own inventory) light it up.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

class UInventoryItem;
struct FInventoryItemDragPayload;

DECLARE_DELEGATE_OneParam(FOnItemDroppedToDestroy, UInventoryItem*);
DECLARE_DELEGATE_RetVal_OneParam(bool, FCanDestroyItem, const UInventoryItem*);

class TYPICALSHOOTER_API SDestroyZone : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDestroyZone)
		: _FrameBrush(nullptr)
	{ }
		/** White pixel frame, tinted by the zone. Must outlive the widget. */
		SLATE_ARGUMENT(const FSlateBrush*, FrameBrush)
		SLATE_EVENT(FCanDestroyItem, CanDestroy)
		SLATE_EVENT(FOnItemDroppedToDestroy, OnItemDropped)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// Drag & drop, also driven directly by tests.
	bool CanAccept(const FInventoryItemDragPayload& Payload) const;
	/** True if the item was accepted and reported. */
	bool DropPayload(const FInventoryItemDragPayload& Payload);

	virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;
	virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;

private:
	FCanDestroyItem CanDestroy;
	FOnItemDroppedToDestroy OnItemDropped;
	bool bArmed = false;
};

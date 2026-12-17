// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/HoldToDestroy.h"
#include "UObject/ObjectKey.h"
#include "InventoryUISubsystem.generated.h"

class IItemsContainer_Model;
class UInventoryComponent;
class UInventoryItem;

DECLARE_MULTICAST_DELEGATE(FOnInventorySelectionChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDisplayedInventoryItemChanged, UInventoryItem*, Item);

/**
 * Per local player inventory UI state shared by every grid:
 * - the hovered (mouse) and the selected (clicked / confirmed) item;
 * - the gamepad / keyboard cursor: a cell of one of the navigable containers (the open inventory screen's grids).
 * Every command (move, rotate, quick transfer, destroy) acts on the displayed item, the one the info panel shows: the
 * selected (picked up) item, else the one pointed at last - under the active cursor, or under the mouse.
 */
UCLASS()
class TYPICALSHOOTER_API UInventoryUISubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** nullptr clears the hover. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetHoveredItem(UInventoryItem* Item);

	/** Selects Item; selecting the already selected item (or nullptr) clears the selection. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SelectItem(UInventoryItem* Item);

	/** Drops every reference to an item that left the UI (removed from its container). */
	void ForgetItem(const UInventoryItem* Item);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInventoryItem* GetHoveredItem() const { return HoveredItem.Get(); }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInventoryItem* GetSelectedItem() const { return SelectedItem.Get(); }

	/** The item commands act on: the selected one, otherwise the item under the active cursor, or the hovered one. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInventoryItem* GetDisplayedItem() const;

	// --- Gamepad / keyboard cursor ---------------------------------------------------------------------------------

	/**
	 * Containers (objects implementing IItemsContainer_Model) the cursor can visit, in switching order = their grids
	 * left to right on screen (MoveCursor crosses grid edges into the neighbour on that side). The cursor
	 * stays in its container if that one is still listed, otherwise it goes to the first one. Empty = hide the cursor.
	 */
	void SetNavigableContainers(const TArray<UObject*>& Containers);

	/** The container the cursor is in (nullptr if none is navigable). */
	UFUNCTION(BlueprintPure, Category = "Inventory|Cursor")
	UObject* GetCursorContainer() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Cursor")
	FHhAxialCoord GetCursorLocation() const { return CursorLocation; }

	/** The cursor is drawn (and drives the info panel) only while active: from the first gamepad / key navigation until the mouse takes over. */
	UFUNCTION(BlueprintPure, Category = "Inventory|Cursor")
	bool IsCursorActive() const { return bCursorActive && GetCursorContainer() != nullptr; }

	void SetCursorActive(bool bActive);

	/**
	 * Moves the cursor to the adjacent cell best matching Direction (x = right, y = up). Straight up / down zig-zags
	 * between the two upper / lower neighbours so the cursor keeps its column. A left / right move past the grid edge
	 * enters the neighbouring container's grid on that side, at its facing edge in the same (nearest) row. Returns false
	 * when there is nowhere to go.
	 */
	bool MoveCursor(const FVector2D& Direction);

	/** Moves the cursor to the next (Step > 0) / previous navigable container, wrapping around; each remembers its cell. */
	void SwitchCursorContainer(int32 Step);

	UFUNCTION(BlueprintPure, Category = "Inventory|Cursor")
	UInventoryItem* GetItemAtCursor() const;

	/**
	 * Gamepad "A" / Enter / left click: with nothing selected selects (picks up) the item at the cell; on the selected
	 * item deselects it; otherwise asks to move the selected item to the cell (swap if occupied, any container).
	 */
	void ConfirmAtCursor();
	/** ConfirmAtCursor for a clicked cell; Container implements IItemsContainer_Model. The mouse hides the cursor. */
	void ConfirmAtCell(UObject* Container, const FHhAxialCoord& Location);

	/**
	 * Asks to move Item to the first free cell of the other navigable container (container <-> player inventory).
	 * False if Item is in none of them, there is no other one, or it is full.
	 */
	bool QuickTransfer(UInventoryItem* Item);

	/** Clears the selection; false if nothing was selected. */
	bool CancelSelection();

	/**
	 * One frame of the destroy key (R-S11) over the displayed item; only items of OwnInventory are destroyed. Returns
	 * the item when its hold is complete.
	 */
	UInventoryItem* TickDestroyHold(bool bHeld, const UInventoryComponent* OwnInventory, float DeltaTime);
	const FHoldToDestroy& GetDestroyHold() const { return DestroyHold; }
	/** The hold's progress changed (fires every frame while the key is held). */
	FSimpleMulticastDelegate OnDestroyHoldChanged;

	/** Hover, selection or cursor changed. */
	FOnInventorySelectionChanged OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnDisplayedInventoryItemChanged OnDisplayedItemChanged;

private:
	void NotifyChanged();
	void ConfirmAt(UObject* Container, const FHhAxialCoord& Location);
	IItemsContainer_Model* GetCursorModel() const;
	/** Puts the cursor into NavigableContainers[Index] at the cell remembered for it (centre by default). */
	void EnterContainer(int32 Index);
	/** Moves the cursor into the container Step (-1 / +1) away at its facing edge; false if there is none. */
	bool CrossIntoNeighbor(int32 Step);
	/** Screen-space x of a cell centre (hex size 1). */
	static double GetCellScreenX(const FHhAxialCoord& Location);

	TWeakObjectPtr<UInventoryItem> HoveredItem;
	TWeakObjectPtr<UInventoryItem> SelectedItem;

	TArray<TWeakObjectPtr<UObject>> NavigableContainers;
	int32 CursorContainerIndex = INDEX_NONE;
	FHhAxialCoord CursorLocation;
	/** Column the cursor tries to keep when moving vertically (screen x, hex size 1). */
	double CursorAnchorX = 0.0;
	TMap<TObjectKey<UObject>, FHhAxialCoord> RememberedCursorLocations;
	bool bCursorActive = false;
	FHoldToDestroy DestroyHold;
};

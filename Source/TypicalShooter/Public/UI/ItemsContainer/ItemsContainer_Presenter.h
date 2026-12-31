// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "UI/ItemsContainer/ItemsContainer_Model.h"
#include "UObject/Object.h"
#include "UObject/ObjectKey.h"
#include "ItemsContainer_Presenter.generated.h"

class FItemGridFeed;
class IItemsContainer_View;
class UInventoryItem;
class UInventoryItem_Presenter;
class UPowerGridComponent;

/** An item of the container the presenter shows (nullptr = none, e.g. the cursor left every item). */
DECLARE_MULTICAST_DELEGATE_OneParam(FContainerItemEvent, UInventoryItem*);
/** A cell of the container the presenter shows, empty or not. */
DECLARE_MULTICAST_DELEGATE_OneParam(FContainerCellEvent, const FHhAxialCoord&);
DECLARE_MULTICAST_DELEGATE_OneParam(FContainerPointedCellEvent, const TOptional<FHhAxialCoord>&);

/**
 * Keeps a container view in sync with a container model (initial fill + add/remove/move events)
 * and turns view input (hover, click, drop) into model requests and UI events.
 */
UCLASS(BlueprintType)
class TYPICALSHOOTER_API UItemsContainer_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** Creates a presenter bound to InModel. The caller must keep a reference (e.g. UInventoryGridWidget::AssignPresenter). */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static UItemsContainer_Presenter* CreatePresenter(const TScriptInterface<IItemsContainer_Model>& InModel);

	virtual void BeginDestroy() override;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetModel(const TScriptInterface<IItemsContainer_Model>& InModel);
	void SetView(const TSharedPtr<IItemsContainer_View>& InView);

	const TScriptInterface<IItemsContainer_Model>& GetModel() const { return Model; }

	UInventoryItem* GetItemInSlot(const FGuid& SlotGuid) const;
	FGuid GetSlotOfItem(const UInventoryItem* Item) const;

	// View input
	/** An item of SourcePresenter's view was dropped at Location of this presenter's view. Returns true if a transfer was requested. */
	bool HandleItemDropped(UItemsContainer_Presenter* SourcePresenter, const FGuid& SourceSlot, const FHhAxialCoord& Location);
	/** The cursor moved onto the item in SlotGuid (invalid guid = onto no item). */
	void HandleItemHovered(const FGuid& SlotGuid);
	/** The mouse drags the item in SlotGuid (invalid guid = the drag is over). */
	void HandleItemDragged(const FGuid& SlotGuid);
	/** The mouse, with or without a dragged item, is over Location (unset = over no cell). */
	void HandleCellPointed(const TOptional<FHhAxialCoord>& Location);
	void HandleCellClicked(const FHhAxialCoord& Location);
	/** The second click of a double click (the first one was reported by HandleCellClicked). */
	void HandleCellDoubleClicked(const FHhAxialCoord& Location);

	FContainerItemEvent OnItemHovered;
	FContainerItemEvent OnItemDragged;
	FContainerPointedCellEvent OnCellPointed;
	FContainerCellEvent OnCellClicked;
	FContainerCellEvent OnCellDoubleClicked;
	/** An item view was removed because the item left the container. */
	FContainerItemEvent OnItemViewRemoved;

private:
	void UnbindModel();
	/** Follows the power grid of the model's inventory, if its actor has one (power grid R16). */
	void BindPowerGrid();
	void UnbindPowerGrid();
	void UpdatePowerGridView() const;
	/** Ports, connections and places by the builds of the model's inventory (ItemUpgrades R38). */
	void UpdateItemGridView() const;
	void UpdateCaptionView() const;
	void RebuildView();
	void AddItemToView(const UInventoryItem* Item, const FHhAxialCoord& Location);

	void OnItemAdded(const UInventoryItem* Item, const FHhAxialCoord& Location);
	void OnItemRemoved(const UInventoryItem* Item);
	void OnItemMoved(const UInventoryItem* Item, const FHhAxialCoord& Location, const FHhAxialCoord& PrevLocation);

	UPROPERTY()
	TScriptInterface<IItemsContainer_Model> Model;

	TWeakPtr<IItemsContainer_View> View;

	TWeakObjectPtr<UPowerGridComponent> PowerGrid;
	FDelegateHandle PowerGridChangedHandle;
	TSharedPtr<FItemGridFeed> ItemGrid;
	FDelegateHandle CaptionChangedHandle;
	FDelegateHandle GridRadiusChangedHandle;
	void UpdateGridRadiusView();

	/** Item presenters by view slot; UPROPERTY keeps them alive. */
	UPROPERTY()
	TMap<FGuid, TObjectPtr<UInventoryItem_Presenter>> PresentersBySlot;

	TMap<TObjectKey<UInventoryItem>, FGuid> SlotsByItem;
	TMap<FGuid, TWeakObjectPtr<UInventoryItem>> ItemsBySlot;
};

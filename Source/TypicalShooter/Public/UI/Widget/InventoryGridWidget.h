// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "HhAxialCoord.h"
#include "Styling/SlateBrush.h"
#include "InventoryGridWidget.generated.h"

class APawn;
class SInventoryGrid;
class UInventoryItem;
class UInventoryUISubsystem;
class UItemCarrySubsystem;
class UItemsContainer_Presenter;

/**
 * UMG wrapper around SInventoryGrid. Assign a container presenter to show its items, or enable
 * bShowOwningPawnInventory to follow the inventory of the owning player's pawn.
 * Hover / click are shared with every other grid through UInventoryUISubsystem (feeds the item info panel).
 */
UCLASS()
class TYPICALSHOOTER_API UInventoryGridWidget : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="InventoryGrid")
	float HexSize = 0.f;

	/** Pick the hex size so that the whole grid (locked cells included) fills the widget, HexSize at most. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="InventoryGrid")
	bool bFitToSize = false;

	/** Grid radius shown in the designer / before a model is assigned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="InventoryGrid")
	int32 PreviewGridRadius = 1;

	/** Show the UInventoryComponent of the owning player's pawn (re-binds when the pawn changes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="InventoryGrid")
	bool bShowOwningPawnInventory = false;

	/** Show the items container the owning player opened on the inventory screen (any AItemsContainer class; keeps
	 *  the last one while closed, the screen hides the grid). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="InventoryGrid")
	bool bShowOpenedContainer = false;

	/** Background cell image: the HUD style's "seal" (HudStyle::CellBrush); colours come from the style palette. */
	const FSlateBrush& GetCellBrush() const { return CellBrush; }

	UFUNCTION(BlueprintCallable, Category="InventoryGrid")
	void AssignPresenter(UItemsContainer_Presenter* InPresenter);

	UFUNCTION(BlueprintPure, Category="InventoryGrid")
	UItemsContainer_Presenter* GetPresenter() const { return Presenter; }

	/** Number of item views currently shown in the grid (0 if the Slate widget isn't built). */
	UFUNCTION(BlueprintPure, Category="InventoryGrid")
	int32 GetNumDisplayedItems() const;

	TSharedPtr<SInventoryGrid> GetSlateGrid() const { return SlateGrid; }

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	// UWidget interface
	virtual TSharedRef<SWidget> RebuildWidget() override;
	// End of UWidget interface

private:
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	void BindOwningPawnInventory();
	void BindOpenedContainer();
	void ShowContainer(class AItemsContainer* Container);
	FDelegateHandle OpenedContainerChangedHandle;
	void ShowPawnInventory(APawn* Pawn);

	UInventoryUISubsystem* GetUISubsystem() const;
	void BindPresenterEvents();
	void UnbindPresenterEvents();
	void SyncCarriedItem();
	UItemCarrySubsystem* GetCarry() const;
	void HandleItemDragged(UInventoryItem* Item);
	void HandleCellPointed(const TOptional<FHhAxialCoord>& Cell);
	void SyncSelection();
	void SyncDestroyHold();

	void HandleItemHovered(UInventoryItem* Item);
	void HandleCellClicked(const FHhAxialCoord& Location);
	void HandleCellDoubleClicked(const FHhAxialCoord& Location);
	void HandleItemViewRemoved(UInventoryItem* Item);

	UPROPERTY(Transient)
	TObjectPtr<UItemsContainer_Presenter> Presenter;

	TSharedPtr<SInventoryGrid> SlateGrid;

	/** Set from the style on rebuild; a property so the cell texture stays referenced while the grid draws it. */
	UPROPERTY(Transient)
	FSlateBrush CellBrush;

	FDelegateHandle SelectionChangedHandle;
	FDelegateHandle DestroyHoldHandle;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InventoryArray.h"
#include "InventoryLayout.h"
#include "Components/ActorComponent.h"
#include "UI/ItemsContainer/ItemsContainer_Model.h"
#include "InventoryComponent.generated.h"

class UInventoryComponent;
class UInventorySlotLayout;

DECLARE_MULTICAST_DELEGATE_TwoParams(FInventoryLayoutChangedDelegate, UInventoryComponent* /*Inventory*/, const FInventoryLayoutChange& /*Change*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInventoryLayoutChanged, UInventoryComponent*, Inventory, const FInventoryLayoutChange&, Change);
DECLARE_MULTICAST_DELEGATE_TwoParams(FInventoryItemStateChangedDelegate, UInventoryComponent* /*Inventory*/, UInventoryItem* /*Item*/);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UInventoryComponent : public UActorComponent, public IItemsContainer_Model
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	virtual void PostInitProperties() override;
	virtual void OnRegister() override;
	virtual void ReadyForReplication() override;

	/** Server only. Returns the created item or nullptr if the location is occupied. */
	UInventoryItem* AddItem(const FInventoryItemManifest& ItemManifest, const FHhAxialCoord& Location);
	bool AddItem(UInventoryItem* Item, const FHhAxialCoord& Location);
	void RemoveItem(const UInventoryItem* Item);
	void RemoveItem(const FHhAxialCoord& Location);
	bool MoveItem(const UInventoryItem* Item, const FHhAxialCoord& Location);
	FORCEINLINE int32 GetNumItems() const { return InventoryArray.GetNumItems(); }

	/**
	 * Server only. Puts Item (placed in this inventory) at Location of Target, which may be this inventory.
	 * If the target cell is occupied the two items swap places, or a stack of the same item there takes what fits
	 * (false if it is full). Between inventories the item is re-created
	 * in the target with UInventoryItem::CloneFor (manifest + instance state).
	 */
	bool TransferItem(UInventoryItem* Item, UInventoryComponent* Target, const FHhAxialCoord& Location);

	/** Server only. Rotates Item (placed in this inventory) clockwise by Steps * 60 degrees. */
	bool RotateItem(UInventoryItem* Item, int32 Steps = 1);

	/** Server only. Removes Item (placed in this inventory) for good; refused while locked. */
	bool DestroyItem(UInventoryItem* Item);

	/** Server only. TransferItem to Target's stacks of the same item, then to its first free cell; false if something is left. */
	bool TransferItemToFreeLocation(UInventoryItem* Item, UInventoryComponent* Target);

	/**
	 * Server: while locked, TransferItem, RotateItem and DestroyItem refuse to touch its items, from either side (a mechanism without its
	 * own power, TileStates R9b). AddItem / RemoveItem still work: the owner's own business.
	 */
	void SetLocked(bool bInLocked) { bLocked = bInLocked; }
	bool IsLocked() const { return bLocked; }

	/** Server: the capacity (replicated); items outside a smaller grid stay where they are. */
	void SetGridRadius(int32 InGridRadius);
	/** The radius capacity upgrades can reach; the UI shows the cells up to it, locked beyond GridRadius. */
	void SetMaxGridRadius(int32 InMaxGridRadius);
	/** The cell takes items: within the grid and, in an inventory with slots, in an open area. */
	virtual bool IsLocationInBounds(const FHhAxialCoord& Location) const override;

	/** Server: the inventory gets slots and areas (the character's, ItemUpgrades R1, R27), its size is the layout's from now on.
	 *  Null = an ordinary grid. */
	void SetSlots(const UInventorySlotLayout* InLayout, const TArray<int32>& InOpenAreas);
	/** Null for an inventory without slots (containers). */
	const UInventorySlotLayout* GetSlotLayout() const { return SlotLayout; }
	/** Server. False if there is no such area or it is open already. */
	bool OpenArea(int32 Area);
	bool IsAreaOpen(const int32 Area) const { return OpenAreas.Contains(Area); }

	/** Server: cells that do not work for a while; their items stay and can be moved. What fuses leave of them: CellOutage::GetDisabled. */
	void SetDisabledCells(const TArray<FHhAxialCoord>& Cells);
	const TArray<FHhAxialCoord>& GetDisabledCells() const { return DisabledCells; }

	/** Roles whose slots are all in closed areas; empty without slots. */
	FGameplayTagContainer GetClosedRoles() const;

	/** First free cell in spiral order from the centre, the slots after all other cells; unset if the grid is full. */
	TOptional<FHhAxialCoord> FindFreeLocation() const;

	UInventoryItem* GetItemAt(const FHhAxialCoord& Location) const { return InventoryArray.GetItemAt(Location); }
	TOptional<FHhAxialCoord> GetItemLocation(const UInventoryItem* Item) const { return InventoryArray.GetItemLocation(Item); }

	/** The inventory behind a container model object: the component itself or the first one on an actor. */
	static UInventoryComponent* FindInventory(UObject* ModelObject);

	/**
	 * Groups mutations into one layout event: while any batch of this inventory is alive nothing is reported; the
	 * outermost batch reports everything that changed when it ends. Every mutation opens its own batch, so a swap or
	 * a transfer is always one event; open one explicitly for multi-step operations (e.g. Take All).
	 */
	struct TYPICALSHOOTER_API FScopedLayoutBatch
	{
		explicit FScopedLayoutBatch(UInventoryComponent* InInventory);
		~FScopedLayoutBatch();
		UE_NONCOPYABLE(FScopedLayoutBatch);
	private:
		TWeakObjectPtr<UInventoryComponent> Inventory;
	};

	/**
	 * Fires once per atomic change of the layout (on the server after each mutation / batch, on clients after each
	 * replication update), when the inventory is consistent again. Carries placement and neighbour changes.
	 */
	FInventoryLayoutChangedDelegate& GetLayoutChangedDelegate() { return LayoutChangedDelegate; }

	/** Blueprint twin of GetLayoutChangedDelegate(). */
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryLayoutChanged OnLayoutChanged;

	/** Items in the (up to six) cells adjacent to Location. */
	TArray<UInventoryItem*> GetNeighborItems(const FHhAxialCoord& Location) const;

	/** Items adjacent to Item; empty if Item is not placed here. */
	TArray<UInventoryItem*> GetItemNeighbors(const UInventoryItem* Item) const;

	/** Reports layout changes since the last report, unless a batch is open (also called after replication updates). */
	void FlushLayoutChange();

	/** Instance state of a placed item changed (e.g. a source clip): server on change, clients on replication. */
	void NotifyItemStateChanged(UInventoryItem* Item);
	FInventoryItemStateChangedDelegate& GetItemStateChangedDelegate() { return ItemStateChangedDelegate; }

	void ProcessItemAdded(const UInventoryItem* Item, const FHhAxialCoord& Location);
	void ProcessItemRemoved(const UInventoryItem* Item, const FHhAxialCoord& Location);
	void ProcessItemMoved(const UInventoryItem* Item, const FHhAxialCoord& Location, const FHhAxialCoord& PrevLocation);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IItemsContainer_Model
	virtual TArray<TPair<UInventoryItem*, FHhAxialCoord>> GetPlacedItems() const override;
	virtual FItemAddedDelegate& GetItemAddedDelegate() override { return OnItemAddedDelegate; }
	virtual FItemRemovedDelegate& GetItemRemovedDelegate() override { return OnItemRemovedDelegate; }
	virtual FItemMovedDelegate& GetItemMovedDelegate() override { return OnItemMovedDelegate; }
	/** With slots: the radius of the whole layout, closed areas included. */
	virtual int32 GetGridRadius() const override;
	virtual int32 GetMaxGridRadius() const override { return FMath::Max(GetGridRadius(), MaxGridRadius); }
	virtual FSimpleMulticastDelegate* GetGridRadiusChangedDelegate() override { return &GridRadiusChangedDelegate; }
	/** Routed through the local ATypicalShooterPlayerController's server RPC; applied directly with authority and no controller. */
	virtual void RequestTransferItem(UInventoryItem* Item, const TScriptInterface<IItemsContainer_Model>& Target, const FHhAxialCoord& Location) override;

private:
	UFUNCTION()
	void OnRep_GridRadius() { GridRadiusChangedDelegate.Broadcast(); }

	/** Size of the hex grid: cells within this distance of the centre. */
	UPROPERTY(ReplicatedUsing = OnRep_GridRadius, EditAnywhere, Category = "Inventory", meta = (ClampMin = 0, ClampMax = 8))
	int32 GridRadius = 0;

	/** Cells up to this radius are shown locked until GridRadius reaches them; 0 = the grid never grows. Not replicated. */
	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (ClampMin = 0, ClampMax = 8))
	int32 MaxGridRadius = 0;

	/** Null = no slots, the grid is GridRadius big. */
	UPROPERTY(ReplicatedUsing = OnRep_GridRadius)
	TObjectPtr<const UInventorySlotLayout> SlotLayout;

	/** Indices of SlotLayout's slots. */
	UPROPERTY(ReplicatedUsing = OnRep_GridRadius)
	TArray<int32> OpenAreas;

	UPROPERTY(ReplicatedUsing = OnRep_GridRadius)
	TArray<FHhAxialCoord> DisabledCells;

	/** The cells that take items or work changed: the radius, the open areas, the disabled ones. */
	FSimpleMulticastDelegate GridRadiusChangedDelegate;

	UPROPERTY(Replicated)
	FInventoryArray InventoryArray;

	FItemAddedDelegate OnItemAddedDelegate;
	FItemRemovedDelegate OnItemRemovedDelegate;
	FItemMovedDelegate OnItemMovedDelegate;
	FInventoryLayoutChangedDelegate LayoutChangedDelegate;
	FInventoryItemStateChangedDelegate ItemStateChangedDelegate;

	/** Server. */
	bool bLocked = false;

	/** Open FScopedLayoutBatch count. */
	int32 LayoutBatchDepth = 0;

	struct FReportedPlacement
	{
		FHhAxialCoord Location;
		int32 Rotation = 0;
	};

	/** Layout as last reported to layout listeners. */
	TMap<TWeakObjectPtr<UInventoryItem>, FReportedPlacement> ReportedLayout;
};

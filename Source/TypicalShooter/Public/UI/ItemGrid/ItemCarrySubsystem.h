// The item the local player is carrying in the inventory (ItemUpgrades R38): dragged with the mouse, or picked up (UInventoryUISubsystem's
// selection).

#pragma once

#include "CoreMinimal.h"
#include "InventoryMove.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "ItemCarrySubsystem.generated.h"

class UInventoryComponent;
class UInventoryItem;

UCLASS()
class TYPICALSHOOTER_API UItemCarrySubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Null = the drag is over. */
	void SetDragged(UInventoryItem* Item);
	/** Null = nothing is carried. */
	UInventoryItem* GetItem() const;

	/** The mouse is over the cell of Inventory's grid (unset = over none of its cells). */
	void SetPointedCell(const UInventoryComponent* Inventory, const TOptional<FHhAxialCoord>& Cell);
	/** What putting the carried item down now would do: at the active cursor, else under the mouse. */
	TOptional<FInventoryMove> GetMove() const;

	/** Fires whenever GetItem or GetMove may have changed. */
	FSimpleMulticastDelegate OnChanged;

private:
	TWeakObjectPtr<UInventoryItem> Dragged;
	TWeakObjectPtr<const UInventoryComponent> PointedInventory;
	FHhAxialCoord PointedCell;
};

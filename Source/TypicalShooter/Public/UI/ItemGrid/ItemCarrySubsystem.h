// The item the local player is carrying in the inventory (ItemUpgrades R38): dragged with the mouse, or picked up (UInventoryUISubsystem's
// selection).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "ItemCarrySubsystem.generated.h"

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

	/** Fires whenever GetItem may have changed. */
	FSimpleMulticastDelegate OnChanged;

private:
	TWeakObjectPtr<UInventoryItem> Dragged;
};

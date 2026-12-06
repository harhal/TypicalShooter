// Refills the emptied power sources in the owner's inventory (power sources R3, R5): an empty source with a refill kind
// takes its resource at once (PowerSourceResource), stays off for its refill time and comes back full; lacking the
// resource it waits and retries whenever the inventory or the owner's health changes. Server only.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "PowerSourceRefillComponent.generated.h"

class UAbilitySystemComponent;
class UInventoryComponent;
class UInventoryItem;
struct FHhAxialCoord;
struct FOnAttributeChangeData;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPowerSourceRefillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPowerSourceRefillComponent();

	/** Item has taken its resource and is waiting out its refill time. */
	bool IsRefilling(const UInventoryItem* Item) const;
	/** Item is an empty refillable source in the inventory that lacks its resource. */
	bool IsWaiting(const UInventoryItem* Item) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleItemAdded(const UInventoryItem* Item, const FHhAxialCoord& Location);
	void HandleItemRemoved(const UInventoryItem* Item);
	void HandleItemStateChanged(UInventoryComponent* InInventory, UInventoryItem* Item);
	void HandleHealthChanged(const FOnAttributeChangeData& Data);

	/** Starts the refill of every empty source in the inventory that can take its resource now. */
	void StartPendingRefills();
	bool TryStartRefill(UInventoryItem& Item);
	void FinishRefill(TWeakObjectPtr<UInventoryItem> Item);
	void CancelRefill(const UInventoryItem* Item);
	/** Empty source with a refill kind, not refilling yet. */
	bool NeedsRefill(const UInventoryItem* Item) const;

	TWeakObjectPtr<UInventoryComponent> Inventory;
	TWeakObjectPtr<UAbilitySystemComponent> Asc;
	FDelegateHandle AddedHandle;
	FDelegateHandle RemovedHandle;
	FDelegateHandle StateChangedHandle;
	FDelegateHandle HealthChangedHandle;
	TMap<TObjectKey<UInventoryItem>, FTimerHandle> Refills;
	/** Taking a resource fires events that would start the same refill again. */
	bool bStartingRefills = false;
};

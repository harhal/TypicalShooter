// Refills the emptied power sources in the owner's inventory (power sources R3, R5): an empty source with a refill kind
// takes its resource at once (PowerSourceResource), stays off for its refill time and comes back full; lacking the
// resource it waits and retries whenever the inventory or the owner's health changes. Runs on the server; the running
// refills (item, end, duration) replicate for the HUD (R13).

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

DECLARE_MULTICAST_DELEGATE(FPowerSourceRefillsChangedDelegate);

/** A running refill: the source item, when it ends (server world time) and how long it takes. */
USTRUCT()
struct FPowerSourceRefill
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UInventoryItem> Item;

	UPROPERTY()
	double EndTime = 0.0;

	UPROPERTY()
	float Duration = 0.f;
};

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPowerSourceRefillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPowerSourceRefillComponent();

	/** Item has taken its resource and is waiting out its refill time (server and clients). */
	bool IsRefilling(const UInventoryItem* Item) const;
	/** Item is an empty refillable source in the inventory that lacks its resource (server and clients). */
	bool IsWaiting(const UInventoryItem* Item) const;
	/** Running refill of Item, null if none. */
	const FPowerSourceRefill* FindRefill(const UInventoryItem* Item) const;
	/** Server world time (clients: the game state's estimate; worlds without a game state: local time). */
	double GetServerTime() const;

	/** Fires when a refill starts or ends (server; clients on replication). */
	FPowerSourceRefillsChangedDelegate& GetRefillsChangedDelegate() { return RefillsChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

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
	/** Removes Item's entry from Refills; true if there was one. */
	bool RemoveRefill(const UInventoryItem* Item);
	/** Empty source with a refill kind, not refilling yet. */
	bool NeedsRefill(const UInventoryItem* Item) const;

	UFUNCTION()
	void OnRep_Refills();

	TWeakObjectPtr<UInventoryComponent> Inventory;
	TWeakObjectPtr<UAbilitySystemComponent> Asc;
	FDelegateHandle AddedHandle;
	FDelegateHandle RemovedHandle;
	FDelegateHandle StateChangedHandle;
	FDelegateHandle HealthChangedHandle;
	/** Server: the timer of each running refill. */
	TMap<TObjectKey<UInventoryItem>, FTimerHandle> RefillTimers;
	/** Taking a resource fires events that would start the same refill again. */
	bool bStartingRefills = false;
	FPowerSourceRefillsChangedDelegate RefillsChangedDelegate;

	UPROPERTY(ReplicatedUsing = OnRep_Refills)
	TArray<FPowerSourceRefill> Refills;
};

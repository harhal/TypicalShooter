// Stored charges of the receivers (power sources R7, R8, R11): after every power grid change and when a slot cooldown
// ends, an uncharged receiver working in its slot (powered with its required power) and not cooling down charges, every
// working charged source feeding it paying 1 charge; a weapon then loads its magazine over its reload time (the weapon
// slot's cooldown). The stored charge is the receiver item's Charge (a weapon: rounds in the magazine). Server only.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "PowerGrid/ReceiverSlots.h"
#include "ReceiverChargeComponent.generated.h"

class UInventoryItem;
class UPowerGridComponent;
class UReceiverCooldownsComponent;
class UShieldComponent;
struct FPowerReceiverParams;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UReceiverChargeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UReceiverChargeComponent();

	/** Charge of a fully charged receiver (R7). */
	static int32 GetFullCharge(const FPowerReceiverParams& Receiver);

	/** Slot's receiver has paid for its charge and is loading it (a weapon reloading, R10). */
	bool IsReloading(EReceiverSlot Slot) const;
	/** Server: finishes the paid reloads at once (the starting loadout comes loaded). */
	void CompleteReloadsNow();
	/** Server: drops a partly spent magazine of the powered weapon so that it reloads (R10); false if it cannot. */
	bool RequestReload();
	/** RequestReload on the server: called directly there, through ServerRequestReload from the owning client. */
	void RequestReloadFromOwner();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerRequestReload();

	void HandleGridChanged(UPowerGridComponent* Grid);
	/** Charges every uncharged receiver working in its slot. */
	void ChargeReceivers();
	/** Pays for Receiver's charge; a weapon then loads over its reload time (the slot cooldown), others at once. */
	void Charge(UPowerGridComponent& Grid, EReceiverSlot Slot, UInventoryItem& Receiver);
	/** Loads the paid magazine of Slot once its reload is over; drops it if the receiver left the slot. */
	void CompleteReload(const UPowerGridComponent& Grid, EReceiverSlot Slot);
	/** Slot is neither cooling down nor holding a raised shield: its receiver may charge (R8, R11). */
	bool IsSlotIdle(EReceiverSlot Slot) const;
	/** A cooldown started: charges what is idle now and arms a timer for the soonest cooldown end. */
	void HandleCooldownsChanged();

	TWeakObjectPtr<UPowerGridComponent> PowerGrid;
	TWeakObjectPtr<UReceiverCooldownsComponent> Cooldowns;
	FDelegateHandle GridChangedHandle;
	FDelegateHandle CooldownsChangedHandle;
	FTimerHandle CooldownEndTimer;
	/** Per slot: the receiver whose paid charge is loading. */
	TStaticArray<TWeakObjectPtr<UInventoryItem>, static_cast<int32>(EReceiverSlot::Count)> PendingReloads;
	/** Charging changes charges, which re-solves the grid and calls back. */
	bool bCharging = false;
};

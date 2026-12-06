// Stored charges of the receivers (power sources R7, R8, R11): after every power grid change and when a slot cooldown
// ends, an uncharged receiver working in its slot (powered with its required power) and not cooling down charges, every
// working charged source feeding it paying 1 charge. The stored charge is the receiver item's Charge. Server only.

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

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleGridChanged(UPowerGridComponent* Grid);
	/** Charges every uncharged receiver working in its slot. */
	void ChargeReceivers();
	void Charge(UPowerGridComponent& Grid, UInventoryItem& Receiver);
	/** Slot is neither cooling down nor holding a raised shield: its receiver may charge (R8, R11). */
	bool IsSlotIdle(EReceiverSlot Slot) const;
	/** A cooldown started: charges what is idle now and arms a timer for the soonest cooldown end. */
	void HandleCooldownsChanged();

	TWeakObjectPtr<UPowerGridComponent> PowerGrid;
	TWeakObjectPtr<UReceiverCooldownsComponent> Cooldowns;
	TWeakObjectPtr<UShieldComponent> Shield;
	FDelegateHandle GridChangedHandle;
	FDelegateHandle CooldownsChangedHandle;
	FTimerHandle CooldownEndTimer;
	/** Charging changes charges, which re-solves the grid and calls back. */
	bool bCharging = false;
};

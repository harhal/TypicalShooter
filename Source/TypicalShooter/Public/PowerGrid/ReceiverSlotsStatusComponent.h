// HUD model of the grenade / shield slots (IReceiverSlots_Model, receiver abilities R19): the slot status
// (ReceiverStatusDisplay::GetStatus) of the owner, with a change event fired on the owner's power grid, cooldown and
// shield changes and when a cooldown ends (a timer), on the server and on clients.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "UI/CombatHud/ReceiverSlots_Model.h"
#include "ReceiverSlotsStatusComponent.generated.h"

class UPowerGridComponent;
class UReceiverCooldownsComponent;
class UShieldComponent;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UReceiverSlotsStatusComponent : public UActorComponent, public IReceiverSlots_Model
{
	GENERATED_BODY()

public:
	UReceiverSlotsStatusComponent();

	// IReceiverSlots_Model
	virtual FReceiverSlotStatus GetHudReceiverSlot(EReceiverSlot Slot) const override;
	virtual FHudReceiverSlotsChangedDelegate& GetHudReceiverSlotsChangedDelegate() override { return ChangedDelegate; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	/** Something changed: tells the listeners and re-arms the timer for the next cooldown end. */
	void HandleChanged();
	void HandleGridChanged(UPowerGridComponent* Grid);
	void ScheduleCooldownEnd();

	TWeakObjectPtr<UPowerGridComponent> Grid;
	TWeakObjectPtr<UReceiverCooldownsComponent> Cooldowns;
	TWeakObjectPtr<UShieldComponent> Shield;
	FTimerHandle CooldownEndTimer;
	FHudReceiverSlotsChangedDelegate ChangedDelegate;
};

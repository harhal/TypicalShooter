// Combat HUD, grenade / shield bars (MVP): what a receiver slots model exposes to the HUD. Implemented by
// UReceiverSlotsStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "UObject/Interface.h"
#include "ReceiverSlots_Model.generated.h"

DECLARE_MULTICAST_DELEGATE(FHudReceiverSlotsChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UReceiverSlots_Model : public UInterface
{
	GENERATED_BODY()
};

class IReceiverSlots_Model
{
	GENERATED_BODY()
public:
	/** State, fill and fill rate of Slot (grenade or shield) now. */
	virtual FReceiverSlotStatus GetHudReceiverSlot(EReceiverSlot Slot) const = 0;
	/**
	 * Fires when a slot's state or fill changes other than by the passing of time (receiver in or out of its slot,
	 * cooldown start and end, shield up / down / hit); a cooldown's fill grows by FillRate in between.
	 */
	virtual FHudReceiverSlotsChangedDelegate& GetHudReceiverSlotsChangedDelegate() = 0;
};

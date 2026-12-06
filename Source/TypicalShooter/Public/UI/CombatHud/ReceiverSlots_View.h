// Combat HUD, grenade / shield bars (MVP): the view the receiver slots presenter pushes into. Implemented by
// SReceiverSlotBars.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverStatusDisplay.h"

class TYPICALSHOOTER_API IReceiverSlots_View
{
public:
	virtual ~IReceiverSlots_View() = default;

	/** Status of Slot as of now; the view advances the fill by Status.FillRate until the next push. */
	virtual void SetSlot(EReceiverSlot Slot, const FReceiverSlotStatus& Status) = 0;
};

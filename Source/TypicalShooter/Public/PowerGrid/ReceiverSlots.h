// Receiver slots: three fixed inventory cells where a powered receiver of the slot's type grants its ability
// (power grid R4, R4a; receiver abilities R1, R2).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "ReceiverSlots.generated.h"

/** Receiver slot, and the receiver type that works in it (receiver abilities R1). */
UENUM(BlueprintType)
enum class EReceiverSlot : uint8
{
	/** Top-left (0,-1). */
	Weapon,
	/** Bottom-left (-1,1). */
	Grenade,
	/** Right (1,0). */
	Shield,
	Count UMETA(Hidden),
};

namespace ReceiverSlots
{
	/** Every slot, in enum order. */
	TYPICALSHOOTER_API TConstArrayView<EReceiverSlot> GetAll();

	/** Cell of Slot: every other cell of the first ring, a triangle pointing right on the pointy-top grid. */
	TYPICALSHOOTER_API FHhAxialCoord GetLocation(EReceiverSlot Slot);

	/** Slot at Location, unset for ordinary cells. Any item may lie in a slot (R4a). */
	TYPICALSHOOTER_API TOptional<EReceiverSlot> GetSlotAt(const FHhAxialCoord& Location);

	inline bool IsSlotCell(const FHhAxialCoord& Location) { return GetSlotAt(Location).IsSet(); }
}

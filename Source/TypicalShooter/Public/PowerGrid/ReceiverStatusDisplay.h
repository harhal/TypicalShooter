// HUD state of the grenade and shield slots (receiver abilities R19): one line per working grenade / shield receiver -
// "ready", the cooldown left, or a raised shield's capacity and time; GetStatus gives the same as a state and a bar fill.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverSlots.h"

class AActor;

/** What a grenade / shield slot shows in the HUD. */
enum class EReceiverSlotState : uint8
{
	/** No working receiver in the slot. */
	Hidden,
	Ready,
	Cooldown,
	/** Shield raised. */
	Active,
};

struct FReceiverSlotStatus
{
	EReceiverSlotState State = EReceiverSlotState::Hidden;
	/** Bar fill 0..1: 1 when ready, the elapsed part of a cooldown, the capacity left of a raised shield. */
	float Fraction = 0.f;
	/** Fill change per second, so a view can advance the bar between updates: 1 / duration while cooling down, else 0. */
	float FillRate = 0.f;
};

namespace ReceiverStatusDisplay
{
	/** "Grenade: ready\nShield: 25/40, 2.0 s"; empty if Pawn has no working grenade or shield receiver. */
	TYPICALSHOOTER_API FText GetText(const AActor& Pawn);

	/** State and bar fill of Slot (grenade or shield) of Pawn. */
	TYPICALSHOOTER_API FReceiverSlotStatus GetStatus(const AActor& Pawn, EReceiverSlot Slot);
}

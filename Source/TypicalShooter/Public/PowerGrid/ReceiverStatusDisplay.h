// HUD state of the receiver slots (receiver abilities R19, power sources R14): a slot is shown while a receiver of its
// type lies in it - "ready", the cooldown (reload) left, a raised shield's capacity and time, or "no power" when it is
// uncharged and unpowered; GetStatus gives the same as a state and a bar fill (a weapon: the magazine).

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverSlots.h"

class AActor;

/** What a grenade / shield slot shows in the HUD. */
enum class EReceiverSlotState : uint8
{
	/** No receiver of the slot's type in the slot. */
	Hidden,
	/** Charged (a weapon: rounds in the magazine). */
	Ready,
	/** Cooling down (a weapon: reloading). */
	Cooldown,
	/** Shield raised. */
	Active,
	/** Uncharged and unpowered: waits for power (power sources R14). */
	NoPower,
};

struct FReceiverSlotStatus
{
	EReceiverSlotState State = EReceiverSlotState::Hidden;
	/** Bar fill 0..1: 1 when ready, the elapsed part of a cooldown, the capacity left of a raised shield. */
	float Fraction = 0.f;
	/** Fill change per second, so a view can advance the bar between updates: 1 / duration while cooling down, else 0. */
	float FillRate = 0.f;
	/** Weapon: rounds in the magazine and its size (power sources R14); 0 for the other slots. */
	int32 Rounds = 0;
	int32 Magazine = 0;
};

namespace ReceiverStatusDisplay
{
	/** "Grenade: ready\nShield: 25/40, 2.0 s"; empty if Pawn has no working grenade or shield receiver. */
	TYPICALSHOOTER_API FText GetText(const AActor& Pawn);

	/** State and bar fill of Slot (grenade or shield) of Pawn. */
	TYPICALSHOOTER_API FReceiverSlotStatus GetStatus(const AActor& Pawn, EReceiverSlot Slot);
}

// HUD text of the grenade and shield slots (receiver abilities R19): one line per working grenade / shield receiver -
// "ready", the cooldown left, or a raised shield's capacity and time.

#pragma once

#include "CoreMinimal.h"

class AActor;

namespace ReceiverStatusDisplay
{
	/** "Grenade: ready\nShield: 25/40, 2.0 s"; empty if Pawn has no working grenade or shield receiver. */
	TYPICALSHOOTER_API FText GetText(const AActor& Pawn);
}

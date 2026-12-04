// Which movement states are client-predicted, and their bits in FSavedMove_Character's compressed flags
// (FLAG_Custom_0..3). A new predicted state = a new entry in the table in MovementStateFlags.cpp.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

namespace MovementStateFlags
{
	/** Compressed-flag bits of the predicted states in States. */
	TYPICALSHOOTER_API uint8 ToFlags(const FGameplayTagContainer& States);

	/** Sets / clears every predicted state in States from Flags; states without a flag are left alone. */
	TYPICALSHOOTER_API void ApplyFlags(uint8 Flags, FGameplayTagContainer& States);
}

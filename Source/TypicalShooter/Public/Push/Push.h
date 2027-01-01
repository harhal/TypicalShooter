// One push as its source asks for it, and the one way to give it (push and stun R1): an enemy accepts it by the numbers of its
// type, any other character and a thing rolling about take it whole; a strong one empties a player's hands (R6, R18).

#pragma once

#include "CoreMinimal.h"

struct TYPICALSHOOTER_API FPush
{
	/** Away from the source; only its horizontal part counts. */
	FVector Direction = FVector::ZeroVector;

	/** Speed it wants to give, cm/s. */
	float Strength = 0.f;

	/** Upward speed, cm/s; shrinks in the same share as the push. */
	float Lift = 0.f;

	/** Stun of the hit itself, on top of what the push turns into (R7); only enemies feel it. */
	float Stun = 0.f;

	/** Server: pushes Target if it is one to be pushed. */
	void ApplyTo(AActor& Target) const;
};

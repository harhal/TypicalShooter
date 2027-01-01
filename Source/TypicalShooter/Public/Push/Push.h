// One push as its source asks for it (push and stun R1); who is pushed decides how much of it to accept.

#pragma once

#include "CoreMinimal.h"

struct FPush
{
	/** Away from the source; only its horizontal part counts. */
	FVector Direction = FVector::ZeroVector;

	/** Speed it wants to give, cm/s. */
	float Strength = 0.f;

	/** Upward speed, cm/s; shrinks in the same share as the push. */
	float Lift = 0.f;
};

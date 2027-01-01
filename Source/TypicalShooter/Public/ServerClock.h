// The server's clock, the same on every machine: for what the server has timed and every machine shows by itself.

#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace ServerClock
{
	/** Seconds; the world's own time without a game state (a test), 0 without a world. */
	TYPICALSHOOTER_API double Now(const UWorld* World);
}

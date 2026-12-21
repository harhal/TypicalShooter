// Whom a dead player watches (GameLoop R13): pure cycling over the players still alive.

#pragma once

#include "CoreMinimal.h"

class AActor;

namespace SpectatorTargets
{
	/**
	 * The candidate Step places after Current, wrapping around; Step 0 keeps Current. Current not among the candidates:
	 * the first one. nullptr when there are none.
	 */
	TYPICALSHOOTER_API AActor* Next(const TArray<AActor*>& Candidates, const AActor* Current, int32 Step);
}

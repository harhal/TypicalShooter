// A seeded pick by weights, for any system (loot, rooms, runs, shops).

#pragma once

#include "CoreMinimal.h"

namespace WeightedRandom
{
	/** Index picked proportionally to Weights (non-positive weights never win); INDEX_NONE if nothing can win. */
	TYPICALSHOOTER_API int32 PickIndex(FRandomStream& Stream, TConstArrayView<float> Weights);
}

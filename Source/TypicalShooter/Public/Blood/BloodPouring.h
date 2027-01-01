// How spilled blood runs into the puddles that lie there (BloodAndLeech R3): the nearest first, each up to a full portion.
// Pure calculation.

#pragma once

#include "CoreMinimal.h"

namespace BloodPouring
{
	struct FPuddle
	{
		FVector Location = FVector::ZeroVector;
		/** 0-1, 1 is full. */
		float Portions = 0.f;
	};

	struct FResult
	{
		/** What each puddle gets, in the order they were given. */
		TArray<float> Added;
		/** What fits none of them. */
		float Left = 0.f;
		/** There is a puddle close by, full or not. */
		bool bPuddleNear = false;
	};

	TYPICALSHOOTER_API FResult Pour(TConstArrayView<FPuddle> Puddles, const FVector& At, float Portions, float MergeDistance);
}

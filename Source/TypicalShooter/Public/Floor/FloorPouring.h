// How something that fell on the floor joins what lies there (blood: BloodAndLeech R3, scrap: DeathEffects R7): the nearest first,
// each up to a full one. Pure calculation.

#pragma once

#include "CoreMinimal.h"

namespace FloorPouring
{
	struct FLying
	{
		FVector Location = FVector::ZeroVector;
		/** 0-1, 1 is full. */
		float Amount = 0.f;
	};

	struct FResult
	{
		/** What each one gets, in the order they were given. */
		TArray<float> Added;
		/** What fits none of them. */
		float Left = 0.f;
		/** There is one close by, full or not. */
		bool bSomeNear = false;
	};

	TYPICALSHOOTER_API FResult Pour(TConstArrayView<FLying> Lying, const FVector& At, float Amount, float MergeDistance);
}

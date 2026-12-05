#pragma once

#include "CoreMinimal.h"

/** Ordering of interaction candidates relative to the camera (Docs/Features/Interaction.md, R2). */
namespace InteractionCandidates
{
	struct FSortParams
	{
		FVector ViewLocation = FVector::ZeroVector;
		/** Camera forward direction (normalized inside). */
		FVector ViewDirection = FVector::ForwardVector;
		/** Interaction range: distances are normalized by it. */
		float Range = 100.f;
		float DistanceWeight = 1.f;
		float AngleWeight = 1.f;
	};

	/** DistanceWeight * (Dist / Range) + AngleWeight * (Angle / 180 deg); lower is better. */
	TYPICALSHOOTER_API float Score(const FSortParams& Params, const FVector& Location);

	/** Indices of Locations ordered by ascending Score; equal scores keep their input order. */
	TYPICALSHOOTER_API TArray<int32> SortOrder(const FSortParams& Params, const TArray<FVector>& Locations);
}

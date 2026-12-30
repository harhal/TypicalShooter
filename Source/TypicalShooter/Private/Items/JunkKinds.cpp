#include "Items/JunkKinds.h"

#include "Algo/Transform.h"
#include "Random/WeightedRandom.h"

int32 JunkKinds::PickIndex(const TConstArrayView<FJunkKindOdds> Kinds, FRandomStream& Random, const TFunctionRef<bool(const FJunkKindOdds&)> IsAllowed)
{
	TArray<float> Weights;
	Algo::Transform(Kinds, Weights, [&IsAllowed](const FJunkKindOdds& Odds) { return IsAllowed(Odds) ? Odds.Weight : 0.f; });
	return WeightedRandom::PickIndex(Random, Weights);
}

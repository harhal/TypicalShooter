#include "LevelGen/Rooms/LevelArenaOptions.h"

#include "Random/WeightedRandom.h"

int32 LevelArenaOptions::PickStyle(const TArray<FLevelArenaStyleOption>& Styles, FRandomStream& Random)
{
	TArray<float> Weights;
	for (const FLevelArenaStyleOption& Style : Styles)
	{
		Weights.Add(Style.Weight);
	}
	return WeightedRandom::PickIndex(Random, Weights);
}

TArray<int32> LevelArenaOptions::OrderCores(const TArray<FLevelArenaCoreOption>& Cores, FRandomStream& Random)
{
	TArray<float> Weights;
	for (const FLevelArenaCoreOption& Core : Cores)
	{
		Weights.Add(Core.Cells.IsEmpty() ? 0.f : Core.Weight);
	}
	TArray<int32> Order;
	for (int32 Core = WeightedRandom::PickIndex(Random, Weights); Core != INDEX_NONE; Core = WeightedRandom::PickIndex(Random, Weights))
	{
		Order.Add(Core);
		Weights[Core] = 0.f;
	}
	return Order;
}

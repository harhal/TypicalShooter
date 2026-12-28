#include "LevelGen/Rooms/LevelArenaOptions.h"

#include "Loot/LootRandom.h"

int32 LevelArenaOptions::PickStyle(const TArray<FLevelArenaStyleOption>& Styles, FRandomStream& Random)
{
	TArray<float> Weights;
	for (const FLevelArenaStyleOption& Style : Styles)
	{
		Weights.Add(Style.Weight);
	}
	return LootRandom::PickWeightedIndex(Random, Weights);
}

TArray<int32> LevelArenaOptions::OrderCores(const TArray<FLevelArenaCoreOption>& Cores, FRandomStream& Random)
{
	TArray<float> Weights;
	for (const FLevelArenaCoreOption& Core : Cores)
	{
		Weights.Add(Core.Cells.IsEmpty() ? 0.f : Core.Weight);
	}
	TArray<int32> Order;
	for (int32 Core = LootRandom::PickWeightedIndex(Random, Weights); Core != INDEX_NONE; Core = LootRandom::PickWeightedIndex(Random, Weights))
	{
		Order.Add(Core);
		Weights[Core] = 0.f;
	}
	return Order;
}

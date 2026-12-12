#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"

const FArenaDestructibleVariant* ArenaDestructibleVariants::Pick(const TArray<FArenaDestructibleVariant>& StyleList,
	const TArray<FArenaDestructibleVariant>& BiomeList, FRandomStream& Random)
{
	const TArray<FArenaDestructibleVariant>& List = StyleList.ContainsByPredicate([](const FArenaDestructibleVariant& Variant)
	{
		return Variant.Weight > 0.f;
	}) ? StyleList : BiomeList;
	float Total = 0.f;
	for (const FArenaDestructibleVariant& Variant : List)
	{
		Total += FMath::Max(Variant.Weight, 0.f);
	}
	if (Total <= 0.f)
	{
		return nullptr;
	}
	float Roll = Random.FRand() * Total;
	const FArenaDestructibleVariant* Last = nullptr;
	for (const FArenaDestructibleVariant& Variant : List)
	{
		if (Variant.Weight <= 0.f)
		{
			continue;
		}
		Last = &Variant;
		Roll -= Variant.Weight;
		if (Roll < 0.f)
		{
			return &Variant;
		}
	}
	return Last;
}

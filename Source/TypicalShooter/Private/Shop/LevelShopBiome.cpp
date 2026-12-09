#include "Shop/LevelShopBiome.h"

TArray<FJunkAmount> ShopPrices::Roll(const FShopPriceRange& Range, FRandomStream& Random)
{
	const int32 Units = Random.RandRange(FMath::Max(1, Range.MinUnits), FMath::Max(1, FMath::Max(Range.MinUnits, Range.MaxUnits)));
	const int32 KindCount = Random.RandRange(1, FMath::Clamp(FMath::Min(Range.MaxKinds, Units), 1, JunkItems::KindCount));
	TArray<EJunkKind> Kinds{EJunkKind::Scrap, EJunkKind::Sulfur, EJunkKind::Gossip};
	for (int32 Index = Kinds.Num() - 1; Index > 0; --Index)
	{
		Kinds.Swap(Index, Random.RandRange(0, Index));
	}
	TArray<FJunkAmount> Price;
	for (int32 Index = 0; Index < KindCount; ++Index)
	{
		Price.Add({Kinds[Index], 1});
	}
	for (int32 Left = Units - KindCount; Left > 0; --Left)
	{
		++Price[Random.RandRange(0, KindCount - 1)].Count;
	}
	return Price;
}

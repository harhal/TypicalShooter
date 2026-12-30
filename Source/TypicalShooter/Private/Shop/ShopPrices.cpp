#include "Shop/ShopPrices.h"

TArray<FJunkAmount> ShopPrices::Roll(const FShopPriceRange& Range, const TConstArrayView<FJunkKindOdds> Kinds, FRandomStream& Random)
{
	const int32 Units = Random.RandRange(FMath::Max(1, Range.MinUnits), FMath::Max(1, FMath::Max(Range.MinUnits, Range.MaxUnits)));
	const int32 KindCount = Random.RandRange(1, FMath::Clamp(FMath::Min(Range.MaxKinds, Units), 1, FMath::Max(1, Kinds.Num())));
	TArray<FJunkAmount> Price;
	const auto FindAmount = [&Price](const FJunkKindOdds& Odds)
	{
		return Price.FindByPredicate([&Odds](const FJunkAmount& Amount) { return Amount.Kind == Odds.Kind; });
	};
	for (int32 Index = 0; Index < KindCount; ++Index)
	{
		// The first one is common: it takes the units the rare ones cannot.
		const int32 Kind = JunkKinds::PickIndex(Kinds, Random,
			[&](const FJunkKindOdds& Odds) { return !FindAmount(Odds) && (!Odds.bRare || !Price.IsEmpty()); });
		if (Kind == INDEX_NONE)
		{
			break;
		}
		Price.Add({Kinds[Kind].Kind, 1});
	}
	for (int32 Left = Price.IsEmpty() ? 0 : Units - Price.Num(); Left > 0; --Left)
	{
		const int32 Kind = JunkKinds::PickIndex(Kinds, Random, [&](const FJunkKindOdds& Odds) { return !Odds.bRare && FindAmount(Odds); });
		++FindAmount(Kinds[Kind])->Count;
	}
	return Price;
}

// Shop prices in junk (LevelStructures R9): a range a price is rolled from (BiomeSettings R6: on the shop style).

#pragma once

#include "CoreMinimal.h"
#include "Shop/JunkPrice.h"
#include "ShopPrices.generated.h"

/** A price rolled from: total junk units and how many different kinds. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShopPriceRange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 1))
	int32 MinUnits = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 1))
	int32 MaxUnits = 1;

	/** At most this many kinds (and never more than units). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 1))
	int32 MaxKinds = 1;

	FShopPriceRange() = default;
	FShopPriceRange(const int32 InMinUnits, const int32 InMaxUnits, const int32 InMaxKinds)
		: MinUnits(InMinUnits), MaxUnits(InMaxUnits), MaxKinds(InMaxKinds) {}
};

namespace ShopPrices
{
	/** A price of MinUnits-MaxUnits junk over 1-MaxKinds different Kinds, each at least one; empty without a kind that is not rare. */
	TYPICALSHOOTER_API TArray<FJunkAmount> Roll(const FShopPriceRange& Range, TConstArrayView<FJunkKindOdds> Kinds, FRandomStream& Random);
}

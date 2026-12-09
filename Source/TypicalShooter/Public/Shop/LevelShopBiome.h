// What a biome's shop sells and for how much (LevelStructures R9).

#pragma once

#include "CoreMinimal.h"
#include "Shop/JunkPrice.h"
#include "LevelShopBiome.generated.h"

class ALevelShopOffer;
class ULootTable;

/** A price rolled from: total junk units and how many different kinds. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShopPriceRange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 1))
	int32 MinUnits = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 1))
	int32 MaxUnits = 4;

	/** At most this many kinds (and never more than units). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 1, ClampMax = 3))
	int32 MaxKinds = 2;

	FShopPriceRange() = default;
	FShopPriceRange(const int32 InMinUnits, const int32 InMaxUnits, const int32 InMaxKinds)
		: MinUnits(InMinUnits), MaxUnits(InMaxUnits), MaxKinds(InMaxKinds) {}
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelShopBiome
{
	GENERATED_BODY()

	/** None = ALevelShopOffer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSoftClassPtr<ALevelShopOffer> OfferClass;

	/** The item on sale is the first non-junk item this table rolls at the level's loot level; none = the biome's table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<const ULootTable> ItemTable;

	/** Offers of one charged battery each. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = 0))
	int32 BatteryOffers = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	bool bSoulOffer = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FShopPriceRange ItemPrice = FShopPriceRange(4, 7, 3);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FShopPriceRange BatteryPrice = FShopPriceRange(1, 2, 1);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FShopPriceRange SoulPrice = FShopPriceRange(2, 4, 2);
};

namespace ShopPrices
{
	/** A price of MinUnits-MaxUnits junk over 1-MaxKinds different kinds, each at least one. */
	TYPICALSHOOTER_API TArray<FJunkAmount> Roll(const FShopPriceRange& Range, FRandomStream& Random);
}

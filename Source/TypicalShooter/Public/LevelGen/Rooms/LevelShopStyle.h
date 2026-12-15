// Shop style (LevelStructures R9, BiomeSettings R6): a room style with what the shop sells and for how much; the item on
// sale comes from the biome's loot table.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "Shop/ShopPrices.h"
#include "LevelShopStyle.generated.h"

class ALevelShopOffer;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelShopStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	/** None = ALevelShopOffer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSoftClassPtr<ALevelShopOffer> OfferClass;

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

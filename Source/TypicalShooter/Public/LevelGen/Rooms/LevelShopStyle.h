// Shop style (LevelStructures R9, BiomeSettings R6): a room style with what the shop sells and for how much; the item on
// sale comes from the biome's shop loot table.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "Shop/ShopPrices.h"
#include "LevelShopStyle.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelShopStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	/** Offers of one charged battery each. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = 0))
	int32 BatteryOffers = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	bool bSoulOffer = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FShopPriceRange ItemPrice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FShopPriceRange BatteryPrice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FShopPriceRange SoulPrice;

	/** The most goods the shop sells, each in a slot of its tile (TileActor R14): the item, the batteries, the soul. */
	int32 GetOfferCount() const { return 1 + BatteryOffers + (bSoulOffer ? 1 : 0); }
};

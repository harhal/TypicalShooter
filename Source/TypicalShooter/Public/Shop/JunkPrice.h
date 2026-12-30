// A shop price in junk (LevelStructures R9, R10): one or more kinds with counts.

#pragma once

#include "CoreMinimal.h"
#include "Shop/JunkItems.h"
#include "JunkPrice.generated.h"

class UInventoryItem;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FJunkAmount
{
	GENERATED_BODY()

	/** Tag of the items that pay it; the kinds of one price share no items. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (Categories = "Item.Kind"))
	FGameplayTag Kind;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = 0))
	int32 Count = 1;
};

namespace JunkPrice
{
	/** Items hold at least the price of every kind (amounts of one kind add up). */
	TYPICALSHOOTER_API bool CanPay(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items);

	/** Exactly the junk paying Price, the first items of each kind in order, a stack once per unit taken from it; empty if Items cannot pay. */
	TYPICALSHOOTER_API TArray<UInventoryItem*> PickPayment(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items);

	/** "2 Chrome + 1 Sulfur". */
	TYPICALSHOOTER_API FText Describe(const TArray<FJunkAmount>& Price);

	/** How much of the price Items hold, per kind in the price's order: "Chrome 1/2 + Sulfur 0/1" (LevelStructures D2). */
	TYPICALSHOOTER_API FText DescribeProgress(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items);
}

// What an emptied source takes to refill (power sources R4): one function per refill kind. Server only.

#pragma once

#include "CoreMinimal.h"

class UAbilitySystemComponent;
class UInventoryComponent;
class UInventoryItem;
struct FPowerSourceParams;
enum class EPowerSourceRefill : uint8;

namespace PowerSourceResource
{
	/** Pain converter: takes HealthCostPercent of max health, never down to 0 or below (R4a). */
	TYPICALSHOOTER_API bool TryTakeHealth(UAbilitySystemComponent& Asc, float HealthCostPercent);

	/** Up to Count items Refill takes from Inventory, in placement order: charged batteries or souls (R4b, R4c). */
	TYPICALSHOOTER_API TArray<UInventoryItem*> FindItems(const UInventoryComponent& Inventory, EPowerSourceRefill Refill, int32 Count);

	/** Energy / soul converter: discharges Count charged batteries or destroys Count souls, if there are that many. */
	TYPICALSHOOTER_API bool TryTakeItems(UInventoryComponent& Inventory, EPowerSourceRefill Refill, int32 Count);

	/** Takes what Source's refill kind needs from the holder (Asc may be null); false, taking nothing, if it lacks it. */
	TYPICALSHOOTER_API bool TryTake(const FPowerSourceParams& Source, UAbilitySystemComponent* Asc, UInventoryComponent& Inventory);
}

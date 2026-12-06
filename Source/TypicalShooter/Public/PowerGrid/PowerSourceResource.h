// What an emptied source takes to refill (power sources R4): one function per refill kind. Server only.

#pragma once

#include "CoreMinimal.h"

class UAbilitySystemComponent;
class UInventoryComponent;
struct FPowerSourceParams;

namespace PowerSourceResource
{
	/** Pain converter: takes HealthCostPercent of max health, never down to 0 or below (R4a). */
	TYPICALSHOOTER_API bool TryTakeHealth(UAbilitySystemComponent& Asc, float HealthCostPercent);

	/** Takes what Source's refill kind needs from the holder (Asc may be null); false, taking nothing, if it lacks it. */
	TYPICALSHOOTER_API bool TryTake(const FPowerSourceParams& Source, UAbilitySystemComponent* Asc, UInventoryComponent& Inventory);
}

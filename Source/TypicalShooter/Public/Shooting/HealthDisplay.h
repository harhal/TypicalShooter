// Text of the HUD health counter.

#pragma once

#include "CoreMinimal.h"

class UAbilitySystemComponent;

namespace HealthDisplay
{
	/** "Health: 73 / 100" (current rounded up); empty without a health attribute set. */
	TYPICALSHOOTER_API FText GetHealthText(const UAbilitySystemComponent& Asc);

	/** "Health: 73 / 100" with Health rounded up. */
	TYPICALSHOOTER_API FText FormatHealth(float Health, float Max);

	/** Current (rounded up) and max health; false without a health attribute set. */
	TYPICALSHOOTER_API bool GetHealth(const UAbilitySystemComponent& Asc, float& OutHealth, float& OutMax);

	/** Health / Max clamped to [0, 1]; 0 without a max. */
	TYPICALSHOOTER_API float GetFraction(float Health, float Max);
}

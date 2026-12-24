// Health as shown on labels and the HUD.

#pragma once

#include "CoreMinimal.h"

namespace HealthDisplay
{
	/** Format with {0} = health rounded up, {1} = max health. */
	TYPICALSHOOTER_API FText FormatHealth(const FText& Format, float Health, float Max);

	/** Health / Max clamped to [0, 1]; 0 without a max. */
	TYPICALSHOOTER_API float GetFraction(float Health, float Max);
}

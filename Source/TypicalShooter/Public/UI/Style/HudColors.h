// State-dependent colours of HUD elements, picked from the HUD style palette.

#pragma once

#include "CoreMinimal.h"

namespace HudColors
{
	/** Player colour; danger at or below UHudStyleSettings::LowHealthFraction of Max; dim without a max. */
	TYPICALSHOOTER_API FLinearColor ForHealth(float Health, float Max);

	/** Name of an interaction target row: interactive when selected, plain text otherwise. */
	TYPICALSHOOTER_API FLinearColor ForInteractionRow(bool bSelected);
}

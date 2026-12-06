// Applies the HUD style (font role + palette colour) to UMG text blocks.

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"

class UTextBlock;

namespace HudTextStyle
{
	TYPICALSHOOTER_API void Apply(UTextBlock& Text, EHudFont Role, EHudColor Color);
}

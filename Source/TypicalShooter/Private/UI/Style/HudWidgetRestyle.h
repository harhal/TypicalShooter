// Editor-only step of the ImportHudAssets commandlet: applies the HUD style to the text blocks of the HUD / inventory
// widget blueprints (font role + palette colour), recompiles and saves them. Re-run after changing UHudStyleSettings.
// Rules: an explicit (blueprint, widget) entry; else text inside a button = Body / Interactive; else Body / Text.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

namespace HudWidgetRestyle
{
	bool RestyleAll();
}

#endif

// Editor-only step of the ImportHudAssets commandlet (Docs/Features/HudStyle.md R6): imports SourceArt/UI/Icons/*.png as
// /Game/Items/Icons/Common/Common/Common textures and puts them on items by display name (ItemIcons::ForName) - loot template default icons,
// the character / container blueprint defaults and the level containers' hand-made manifests. Saves changed packages.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

namespace HudItemIconsStep
{
	bool Run();
}

#endif

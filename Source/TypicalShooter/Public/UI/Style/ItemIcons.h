// Pixel item icons (Docs/Features/HudStyle.md R6): /Game/Items/Icons/Common/Common/Common/T_Icon_<Name> (edited by hand). An
// item made in code gets the icon whose key its display name contains (ItemIcons::ForName).

#pragma once

#include "CoreMinimal.h"

class UTexture2D;

namespace ItemIcons
{
	/** Content folder of the imported icons. */
	inline constexpr const TCHAR* Folder = TEXT("/Game/Items/Icons/Common/Common/Common");

	/** Icon name for an item display name ("Grenade Receiver" -> "GrenadeReceiver"); empty if none fits. */
	TYPICALSHOOTER_API FString ForName(const FString& DisplayName);

	/** The imported icon texture of Name, or null. */
	TYPICALSHOOTER_API UTexture2D* Find(const FString& Name);
}

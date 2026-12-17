// What the line at the bottom of the inventory screen says (InventoryUI R-S12): the screen's commands with the keys of
// the device the player used last, rebound keys included.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/InputSettings.h"

class UEnhancedInputUserSettings;

struct FInventoryKeyHint
{
	/** Key cap: "LMB", "Q", "RT". */
	FText Key;
	FText Label;
};

namespace InventoryKeyHints
{
	/** Commands between two grids only with a container. Settings = the player's keys; null = the default ones. */
	TYPICALSHOOTER_API TArray<FInventoryKeyHint> Make(EHardwareDevicePrimaryType Device, bool bContainerShown,
		const UEnhancedInputUserSettings* Settings);

	/** Short name that fits a key cap. */
	TYPICALSHOOTER_API FText GetKeyLabel(const FKey& Key);
}

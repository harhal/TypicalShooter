#pragma once

#include "CoreMinimal.h"
#include "GameFramework/InputSettings.h"

/** Interact key shown on the selected interaction list row (Docs/Features/Interaction.md, R5). */
namespace InteractionKeyHint
{
	/** "X" (gamepad face button left) for a gamepad, else "E". */
	TYPICALSHOOTER_API FText Label(EHardwareDevicePrimaryType LastUsedDevice);

	/** Device type the local player used last (Unspecified when unknown, e.g. without Slate). */
	TYPICALSHOOTER_API EHardwareDevicePrimaryType LastUsedDevice(const APlayerController* Player);
}

// Input of a screen that holds the player like the inventory (pause menu, lobby station; GameLoop R4, R17): movement and
// look ignored (the controller's stacked flags), the dialog context added on top (consumes up / down, A / Enter, B / right
// mouse), then the controller re-applies its input mode (cursor) and its screen state (HUD).

#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UInputMappingContext;

namespace ModalScreenInput
{
	/** Every Set(true) needs one Set(false). DialogIMC caches the loaded context. */
	TYPICALSHOOTER_API void Set(APlayerController* Controller, TObjectPtr<UInputMappingContext>& DialogIMC, int32 Priority, bool bEnabled);
}

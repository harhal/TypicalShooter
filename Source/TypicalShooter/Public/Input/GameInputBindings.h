// Keyboard / mouse rebinding of the game's mappable actions (InventoryUI R-I2): Enhanced Input user settings (Player
// Mappable Keys) hold the player's keys, saved in the local player's save slot and applied when the control mappings
// are rebuilt. The rebind screen reads and changes the keys through these functions.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UEnhancedInputLocalPlayerSubsystem;
class UEnhancedInputUserSettings;

/** One row of the rebind screen. */
struct FGameInputBinding
{
	/** The action's asset name (IA_CoolWeapon). */
	FName Action;
	/** Player Mappable Keys name (CoolWeapon). */
	FName MappingName;
	FText DisplayName;
	FText Category;
	/** The player's key (the default one unless rebound). */
	FKey Key;
	FKey DefaultKey;
};

namespace GameInputBindings
{
	/** Registers all game contexts with the user settings, so their mappable keys exist before a context is added. */
	TYPICALSHOOTER_API void RegisterContexts(UEnhancedInputLocalPlayerSubsystem& Subsystem);

	/** The mappable actions (context and mapping order of the assets) with their current keyboard / mouse keys. */
	TYPICALSHOOTER_API TArray<FGameInputBinding> GetKeyboardBindings(const UEnhancedInputUserSettings& Settings);

	/** Keys a rebind accepts: keyboard and mouse buttons, not axes, the gamepad or Escape. */
	TYPICALSHOOTER_API bool CanBindKey(const FKey& Key);

	/** Maps the action's keyboard slot to Key and saves; false if the key or action is not accepted. */
	TYPICALSHOOTER_API bool Rebind(UEnhancedInputUserSettings& Settings, FName Action, const FKey& Key);

	/** Restores every default key and saves. */
	TYPICALSHOOTER_API void ResetAll(UEnhancedInputUserSettings& Settings);
}

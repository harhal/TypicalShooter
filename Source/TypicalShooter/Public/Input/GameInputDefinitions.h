// The game's own input actions and mapping contexts (InventoryUI R-I1, RemoveGenerators R4): IA_* / IMC_* assets in
// /Game/Input/Actions|Contexts/Common/Common/Common, edited by hand in the editor. Code only knows the contexts it adds
// and the action names it binds; keys, slots, rebind names and groups are read from the assets.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UserSettings/EnhancedInputUserSettings.h"

class UInputAction;
class UInputMappingContext;

/** The contexts the game adds. */
enum class EGameInputContext : uint8
{
	/** Always on: gamepad inventory toggle / interact, choosing the interaction target. */
	Gameplay,
	/** While the inventory screen is open; consumes its keys. */
	Inventory,
	/** The pawn's attacks, sprint, reload. */
	Attack,
	/** While the pause menu or a lobby station screen is open; consumes its keys. */
	Dialog,
};

namespace GameInput
{
	/** Where the actions (IA_*) / contexts (IMC_*) live (Docs/ContentLayout.md). */
	TYPICALSHOOTER_API FString GetActionsFolder();
	TYPICALSHOOTER_API FString GetContextsFolder();
	/** Asset name of the context (IMC_Gamepad, IMC_Inventory, IMC_Attack, IMC_Dialog). */
	TYPICALSHOOTER_API FName GetContextName(EGameInputContext Context);
	/** Every context, in the order the rebind screen lists their actions (combat first). */
	TYPICALSHOOTER_API TConstArrayView<EGameInputContext> GetContexts();

	/** The asset of the action / context; nullptr (and an error in the log) if it is missing. */
	TYPICALSHOOTER_API UInputAction* LoadAction(FName Name);
	TYPICALSHOOTER_API UInputMappingContext* LoadContext(EGameInputContext Context);

	/** The actions the player may rebind (with Player Mappable Keys settings), in context and mapping order. */
	TYPICALSHOOTER_API TArray<const UInputAction*> GetMappableActions();
	/** Player Mappable Keys name of the action (its settings' Name); NAME_None if it is not mappable. */
	TYPICALSHOOTER_API FName GetMappingName(const UInputAction& Action);
	/** The key slot of the action's first keyboard / mouse key: the index of that mapping among the action's mappings in
	 *  the first context mapping it; EPlayerMappableKeySlot::Unspecified if it has none. */
	TYPICALSHOOTER_API EPlayerMappableKeySlot GetKeyboardSlot(FName Action);
	/** The action's first keyboard / mouse key in the contexts. */
	TYPICALSHOOTER_API FKey GetDefaultKeyboardKey(FName Action);
	/** The action's first gamepad key in the context; EKeys::Invalid if none. */
	TYPICALSHOOTER_API FKey FindGamepadKey(EGameInputContext Context, FName Action);
	/** The action's first gamepad / keyboard-and-mouse key in any IMC_* of the contexts folder (IMC_Default included,
	 *  the contexts in name order): for keys that are not rebound, such as the template's Tab / E; EKeys::Invalid if none. */
	TYPICALSHOOTER_API FKey FindKeyInAnyContext(FName Action, bool bGamepad);
}

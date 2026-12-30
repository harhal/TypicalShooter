// The game's own input actions and mapping contexts (InventoryUI R-I1, RemoveGenerators R4): IA_* / IMC_* assets edited by
// hand. Code only knows their roles, UGameInputSettings says which asset plays each; keys, slots, rebind names and groups
// are read from the assets.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "GameInputDefinitions.generated.h"

class UInputAction;
class UInputMappingContext;

/** The actions the code binds or shows in hints. */
UENUM()
enum class EGameInputAction : uint8
{
	Interact,
	InteractionSelect,
	ToggleInventory,
	KeyBindings,
	PauseMenu,
	PrimaryAttack,
	Grenade,
	Shield,
	Sprint,
	SprintToggle,
	Reload,
	Dodge,
	/** The weapons of the row, left to right (ItemUpgrades R16). */
	Weapon1,
	Weapon2,
	Weapon3,
	WeaponWheel,
	InventoryNavigate,
	InventoryConfirm,
	InventoryCancel,
	InventorySwitchGrid,
	InventoryTake,
	InventoryTakeAll,
	InventoryRotate,
	InventoryDestroy,
	DialogNavigate,
	DialogConfirm,
	DialogCancel,
	Count UMETA(Hidden),
};

/** The contexts the game adds. */
UENUM()
enum class EGameInputContext : uint8
{
	/** Always on: gamepad inventory toggle / interact, choosing the interaction target. */
	Gameplay,
	/** While the inventory screen is open; consumes its keys. */
	Inventory,
	/** The pawn's attacks, sprint, dodge, reload. */
	Attack,
	/** While the pause menu or a lobby station screen is open; consumes its keys. */
	Dialog,
};

namespace GameInput
{
	/** Asset name of the action / context; NAME_None if it is not set. */
	TYPICALSHOOTER_API FName GetActionName(EGameInputAction Action);
	TYPICALSHOOTER_API FName GetContextName(EGameInputContext Context);
	/** Every context, in the order the rebind screen lists their actions (combat first). */
	TYPICALSHOOTER_API TConstArrayView<EGameInputContext> GetContexts();

	/** The asset of the action / context; nullptr (and an error in the log) if it is missing. */
	TYPICALSHOOTER_API UInputAction* LoadAction(EGameInputAction Action);
	/** One of the game's actions by its asset name. */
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
	/** The action's first gamepad / keyboard-and-mouse key in any mapping context asset (IMC_Default included, in name
	 *  order): for keys that are not rebound, such as the template's Tab / E; EKeys::Invalid if none. */
	TYPICALSHOOTER_API FKey FindKeyInAnyContext(FName Action, bool bGamepad);

	/** Short name of the key for hints: "X", "RT", "LMB"... */
	TYPICALSHOOTER_API FText GetKeyLabel(const FKey& Key);
}

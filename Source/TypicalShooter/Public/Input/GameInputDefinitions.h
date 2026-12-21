// The game's own input actions and mapping contexts (InventoryUI R-I1): one table in code, turned into IA_* / IMC_*
// assets in /Game/Input/Actions|Contexts/Common/Common/Common by -run=ApplyInputContent; the controller and the attack input load those assets.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "InputActionValue.h"
#include "UserSettings/EnhancedInputUserSettings.h"

class UInputAction;
class UInputMappingContext;

/** How a key's value reaches its action. */
enum class EGameInputAxis : uint8
{
	AsIs,
	Negate,
	/** Button value onto the Y axis. */
	Swizzle,
	SwizzleNegate,
};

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

struct FGameInputActionDef
{
	/** Asset name, e.g. IA_InventoryNavigate. */
	FName Name;
	EInputActionValueType ValueType = EInputActionValueType::Boolean;
	/** Shown on the rebind screen. */
	FText DisplayName;
	/** Lives in another folder (template assets the blueprints already use), not generated. */
	const TCHAR* ExistingPath = nullptr;
	/** The player may rebind its keyboard / mouse key (Player Mappable Keys, InventoryUI R-I2). */
	bool bPlayerMappable = false;
	/** Rebind screen group. */
	FText Category;
};

struct FGameInputMappingDef
{
	FName Action;
	FKey Key;
	EGameInputAxis Axis = EGameInputAxis::AsIs;
};

struct FGameInputContextDef
{
	EGameInputContext Context = EGameInputContext::Gameplay;
	FName Name;
	TArray<FGameInputMappingDef> Mappings;
};

namespace GameInput
{
	/** Where the generated actions (IA_*) / contexts (IMC_*) live: Input/Actions, Input/Contexts (Docs/ContentLayout.md). */
	TYPICALSHOOTER_API FString GetActionsFolder();
	TYPICALSHOOTER_API FString GetContextsFolder();
	TYPICALSHOOTER_API const TArray<FGameInputActionDef>& GetActions();
	TYPICALSHOOTER_API const TArray<FGameInputContextDef>& GetContexts();
	TYPICALSHOOTER_API const FGameInputActionDef* FindAction(FName Name);
	TYPICALSHOOTER_API const FGameInputContextDef& GetContextDef(EGameInputContext Context);
	/** Object path of the action's / context's asset. */
	TYPICALSHOOTER_API FString GetActionPath(const FGameInputActionDef& Action);
	TYPICALSHOOTER_API FString GetContextPath(const FGameInputContextDef& Context);

	/** The asset of the action / context; nullptr (and an error in the log) if it was not generated. */
	TYPICALSHOOTER_API UInputAction* LoadAction(FName Name);
	TYPICALSHOOTER_API UInputMappingContext* LoadContext(EGameInputContext Context);

	/** Player Mappable Keys name of the action: its asset name without "IA_" (e.g. Reload). */
	TYPICALSHOOTER_API FName GetMappingName(const FGameInputActionDef& Action);
	/** The key slot of the action's first keyboard / mouse key: keys fill slots in the table's order (one context per
	 *  action); EPlayerMappableKeySlot::Unspecified if it has none. */
	TYPICALSHOOTER_API EPlayerMappableKeySlot GetKeyboardSlot(FName Action);
	/** The action's first keyboard / mouse key in the table. */
	TYPICALSHOOTER_API FKey GetDefaultKeyboardKey(FName Action);

	/** Sets the action's value type and, for mappable ones, its player mappable key settings (name, display name). */
	TYPICALSHOOTER_API void ApplyAction(UInputAction& Action, const FGameInputActionDef& Def);
	/** Replaces the context's mappings with the definition's; FindActionAsset gives each action's object. */
	TYPICALSHOOTER_API void FillContext(UInputMappingContext& Context, const FGameInputContextDef& Def,
		TFunctionRef<const UInputAction*(FName)> FindActionAsset);
}

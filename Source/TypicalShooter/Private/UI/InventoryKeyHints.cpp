#include "UI/InventoryKeyHints.h"

#include "Input/GameInputBindings.h"
#include "Input/GameInputDefinitions.h"

#define LOCTEXT_NAMESPACE "InventoryKeyHints"

namespace InventoryKeyHints
{
	FKey FindGamepadKey(const FName Action)
	{
		return GameInput::FindGamepadKey(EGameInputContext::Inventory, Action);
	}

	FKey FindKeyboardKey(const FName Action, const UEnhancedInputUserSettings* Settings)
	{
		if (Settings)
		{
			for (const FGameInputBinding& Binding : GameInputBindings::GetKeyboardBindings(*Settings))
			{
				if (Binding.Action == Action)
				{
					return Binding.Key;
				}
			}
		}
		return GameInput::GetDefaultKeyboardKey(Action);
	}
}

FText InventoryKeyHints::GetKeyLabel(const FKey& Key)
{
	return GameInput::GetKeyLabel(Key);
}

TArray<FInventoryKeyHint> InventoryKeyHints::Make(const EHardwareDevicePrimaryType Device, const bool bContainerShown,
	const UEnhancedInputUserSettings* Settings)
{
	const bool bGamepad = Device == EHardwareDevicePrimaryType::Gamepad;
	TArray<FInventoryKeyHint> Hints;
	auto Add = [&Hints](const FKey& Key, const FText& Label)
	{
		if (Key.IsValid())
		{
			Hints.Add({GetKeyLabel(Key), Label});
		}
	};
	auto AddAction = [&Add, bGamepad, Settings](const FName Action, const FText& Label)
	{
		Add(bGamepad ? FindGamepadKey(Action) : FindKeyboardKey(Action, Settings), Label);
	};

	// The mouse click works whatever key confirms on the keyboard.
	Add(bGamepad ? FindGamepadKey(GameInput::GetActionName(EGameInputAction::InventoryConfirm)) : EKeys::LeftMouseButton, LOCTEXT("Confirm", "Pick up / place"));
	if (bContainerShown)
	{
		AddAction(GameInput::GetActionName(EGameInputAction::InventoryTake), LOCTEXT("Transfer", "Transfer"));
		AddAction(GameInput::GetActionName(EGameInputAction::InventoryTakeAll), LOCTEXT("TakeAll", "Take all"));
	}
	AddAction(GameInput::GetActionName(EGameInputAction::InventoryRotate), LOCTEXT("Rotate", "Rotate"));
	AddAction(GameInput::GetActionName(EGameInputAction::InventoryDestroy), LOCTEXT("Destroy", "Hold: destroy"));
	AddAction(GameInput::GetActionName(EGameInputAction::InventoryCancel), LOCTEXT("Back", "Back"));
	// Not rebindable; the keyboard key lives in the template's IMC_Default.
	Add(GameInput::FindKeyInAnyContext(GameInput::GetActionName(EGameInputAction::ToggleInventory), bGamepad), LOCTEXT("Close", "Close"));
	return Hints;
}

#undef LOCTEXT_NAMESPACE

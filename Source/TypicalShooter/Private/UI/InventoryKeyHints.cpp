#include "UI/InventoryKeyHints.h"

#include "Input/GameInputBindings.h"
#include "Input/GameInputDefinitions.h"
#include "UI/InventoryUISettings.h"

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
	auto Add = [&Hints](const EGameInputAction Action, const FKey& Key)
	{
		if (Key.IsValid())
		{
			Hints.Add({GetKeyLabel(Key), UInventoryUISettings::Get().KeyHintLabels.FindRef(Action)});
		}
	};
	auto AddAction = [&Add, bGamepad, Settings](const EGameInputAction Action)
	{
		const FName Name = GameInput::GetActionName(Action);
		Add(Action, bGamepad ? FindGamepadKey(Name) : FindKeyboardKey(Name, Settings));
	};

	// The mouse click works whatever key confirms on the keyboard.
	using enum EGameInputAction;
	Add(InventoryConfirm, bGamepad ? FindGamepadKey(GameInput::GetActionName(InventoryConfirm)) : EKeys::LeftMouseButton);
	if (bContainerShown)
	{
		AddAction(InventoryTake);
		AddAction(InventoryTakeAll);
	}
	AddAction(InventoryRotate);
	AddAction(InventoryDestroy);
	AddAction(InventoryCancel);
	// Not rebindable; the keyboard key lives in the template's IMC_Default.
	Add(ToggleInventory, GameInput::FindKeyInAnyContext(GameInput::GetActionName(ToggleInventory), bGamepad));
	return Hints;
}

#include "UI/InventoryKeyHints.h"

#include "Input/GameInputBindings.h"
#include "Input/GameInputDefinitions.h"

#define LOCTEXT_NAMESPACE "InventoryKeyHints"

namespace InventoryKeyHints
{
	FKey FindGamepadKey(const FName Action)
	{
		const FGameInputMappingDef* Mapping = GameInput::GetContextDef(EGameInputContext::Inventory).Mappings.FindByPredicate(
			[Action](const FGameInputMappingDef& Each) { return Each.Action == Action && Each.Key.IsGamepadKey(); });
		return Mapping ? Mapping->Key : EKeys::Invalid;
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
	static const TMap<FKey, FText> Short = {
		{EKeys::Gamepad_FaceButton_Bottom, INVTEXT("A")},
		{EKeys::Gamepad_FaceButton_Right, INVTEXT("B")},
		{EKeys::Gamepad_FaceButton_Left, INVTEXT("X")},
		{EKeys::Gamepad_FaceButton_Top, INVTEXT("Y")},
		{EKeys::Gamepad_RightTrigger, INVTEXT("RT")},
		{EKeys::Gamepad_RightThumbstick, INVTEXT("R3")},
		{EKeys::Gamepad_Special_Left, LOCTEXT("View", "View")},
		{EKeys::LeftMouseButton, LOCTEXT("LeftMouse", "LMB")},
		{EKeys::RightMouseButton, LOCTEXT("RightMouse", "RMB")},
		{EKeys::Delete, LOCTEXT("Delete", "Del")},
	};
	const FText* Label = Short.Find(Key);
	return Label ? *Label : Key.GetDisplayName(false);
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
	auto AddAction = [&Add, bGamepad, Settings](const TCHAR* Action, const FText& Label)
	{
		Add(bGamepad ? FindGamepadKey(Action) : FindKeyboardKey(Action, Settings), Label);
	};

	// The mouse click works whatever key confirms on the keyboard.
	Add(bGamepad ? FindGamepadKey(TEXT("IA_InventoryConfirm")) : EKeys::LeftMouseButton, LOCTEXT("Confirm", "Pick up / place"));
	if (bContainerShown)
	{
		AddAction(TEXT("IA_InventoryTake"), LOCTEXT("Transfer", "Transfer"));
		AddAction(TEXT("IA_InventoryTakeAll"), LOCTEXT("TakeAll", "Take all"));
	}
	AddAction(TEXT("IA_InventoryRotate"), LOCTEXT("Rotate", "Rotate"));
	AddAction(TEXT("IA_InventoryDestroy"), LOCTEXT("Destroy", "Hold: destroy"));
	AddAction(TEXT("IA_InventoryCancel"), LOCTEXT("Back", "Back"));
	// Not rebindable; the keyboard key lives in the template's IMC_Default.
	Add(bGamepad ? EKeys::Gamepad_Special_Left : EKeys::Tab, LOCTEXT("Close", "Close"));
	return Hints;
}

#undef LOCTEXT_NAMESPACE

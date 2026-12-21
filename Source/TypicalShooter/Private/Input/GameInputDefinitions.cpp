#include "Input/GameInputDefinitions.h"

#include "Content/ContentLayout.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PlayerMappableKeySettings.h"
#include "TypicalShooter.h"

#define LOCTEXT_NAMESPACE "GameInput"

namespace GameInputPrivate
{
	using EAxis = EGameInputAxis;
	using EType = EInputActionValueType;

	TArray<FGameInputActionDef> MakeActions()
	{
		return {
			{TEXT("IA_ToggleInventory"), EType::Boolean, LOCTEXT("ToggleInventory", "Inventory"), TEXT("/Game/Input/Actions/Common/Common/Common/IA_ToggleInventory.IA_ToggleInventory")},
			{TEXT("IA_Interact"), EType::Boolean, LOCTEXT("Interact", "Interact"), TEXT("/Game/Input/Actions/Common/Common/Common/IA_Interact.IA_Interact")},
			{TEXT("IA_InteractionSelect"), EType::Axis1D, LOCTEXT("InteractionSelect", "Choose target")},
			{TEXT("IA_KeyBindings"), EType::Boolean, LOCTEXT("KeyBindings", "Key bindings")},
			{TEXT("IA_PrimaryAttack"), EType::Boolean, LOCTEXT("PrimaryAttack", "Fire")},
			{TEXT("IA_Grenade"), EType::Boolean, LOCTEXT("Grenade", "Grenade")},
			{TEXT("IA_Shield"), EType::Boolean, LOCTEXT("Shield", "Shield")},
			{TEXT("IA_Sprint"), EType::Boolean, LOCTEXT("Sprint", "Sprint (hold)")},
			{TEXT("IA_SprintToggle"), EType::Boolean, LOCTEXT("SprintToggle", "Sprint (toggle)")},
			{TEXT("IA_Reload"), EType::Boolean, LOCTEXT("Reload", "Reload")},
			{TEXT("IA_InventoryNavigate"), EType::Axis2D, LOCTEXT("InventoryNavigate", "Move cursor")},
			{TEXT("IA_InventoryConfirm"), EType::Boolean, LOCTEXT("InventoryConfirm", "Select / move item")},
			{TEXT("IA_InventoryCancel"), EType::Boolean, LOCTEXT("InventoryCancel", "Back")},
			{TEXT("IA_InventorySwitchGrid"), EType::Axis1D, LOCTEXT("InventorySwitchGrid", "Switch grid")},
			{TEXT("IA_InventoryTake"), EType::Boolean, LOCTEXT("InventoryQuickTransfer", "Transfer item")},
			{TEXT("IA_InventoryTakeAll"), EType::Boolean, LOCTEXT("InventoryTakeAll", "Take all")},
			{TEXT("IA_InventoryRotate"), EType::Boolean, LOCTEXT("InventoryRotate", "Rotate item")},
			{TEXT("IA_InventoryDestroy"), EType::Boolean, LOCTEXT("InventoryDestroy", "Destroy item (hold)")},
			{TEXT("IA_PauseMenu"), EType::Boolean, LOCTEXT("PauseMenu", "Menu")},
			{TEXT("IA_DialogNavigate"), EType::Axis1D, LOCTEXT("DialogNavigate", "Choose (menu)")},
			{TEXT("IA_DialogConfirm"), EType::Boolean, LOCTEXT("DialogConfirm", "Confirm")},
			{TEXT("IA_DialogCancel"), EType::Boolean, LOCTEXT("DialogCancel", "Cancel")},
		};
	}

	/** Actions the player rebinds on the keyboard / mouse, with their screen group. */
	void MarkMappable(TArray<FGameInputActionDef>& Actions)
	{
		const FText Combat = LOCTEXT("Combat", "Combat");
		const FText InventoryGroup = LOCTEXT("InventoryGroup", "Inventory");
		const TPair<const TCHAR*, FText> Mappable[] = {
			{TEXT("IA_PrimaryAttack"), Combat}, {TEXT("IA_Grenade"), Combat}, {TEXT("IA_Shield"), Combat},
			{TEXT("IA_Sprint"), Combat}, {TEXT("IA_Reload"), Combat},
			{TEXT("IA_InventoryConfirm"), InventoryGroup}, {TEXT("IA_InventoryTake"), InventoryGroup},
			{TEXT("IA_InventoryTakeAll"), InventoryGroup}, {TEXT("IA_InventoryRotate"), InventoryGroup},
			{TEXT("IA_InventoryDestroy"), InventoryGroup}};
		for (const TPair<const TCHAR*, FText>& Entry : Mappable)
		{
			FGameInputActionDef* Action = Actions.FindByPredicate([&Entry](const FGameInputActionDef& Each) { return Each.Name == Entry.Key; });
			check(Action);
			Action->bPlayerMappable = true;
			Action->Category = Entry.Value;
		}
	}

	TArray<FGameInputContextDef> MakeContexts()
	{
		// Gameplay (always on): View opens the inventory, X interacts (keyboard Tab / E live in IMC_Default); the
		// interaction target choice, +1 = next (down the list). While the inventory is open its context consumes the D-pad.
		// F1 toggles the key bindings screen; Esc / Menu the pause menu (in the editor Esc ends PIE: Shift+Esc reaches the
		// game, the mapping has no modifiers).
		FGameInputContextDef Gameplay{EGameInputContext::Gameplay, TEXT("IMC_Gamepad"), {
			{TEXT("IA_ToggleInventory"), EKeys::Gamepad_Special_Left},
			{TEXT("IA_Interact"), EKeys::Gamepad_FaceButton_Left},
			{TEXT("IA_InteractionSelect"), EKeys::Gamepad_DPad_Down},
			{TEXT("IA_InteractionSelect"), EKeys::Gamepad_DPad_Up, EAxis::Negate},
			{TEXT("IA_InteractionSelect"), EKeys::MouseScrollDown},
			{TEXT("IA_InteractionSelect"), EKeys::MouseScrollUp, EAxis::Negate},
			{TEXT("IA_KeyBindings"), EKeys::F1},
			{TEXT("IA_PauseMenu"), EKeys::Escape},
			{TEXT("IA_PauseMenu"), EKeys::Gamepad_Special_Right}}};

		FGameInputContextDef Inventory{EGameInputContext::Inventory, TEXT("IMC_Inventory"), {
			{TEXT("IA_InventoryNavigate"), EKeys::Gamepad_DPad_Right},
			{TEXT("IA_InventoryNavigate"), EKeys::Gamepad_DPad_Left, EAxis::Negate},
			{TEXT("IA_InventoryNavigate"), EKeys::Gamepad_DPad_Up, EAxis::Swizzle},
			{TEXT("IA_InventoryNavigate"), EKeys::Gamepad_DPad_Down, EAxis::SwizzleNegate},
			{TEXT("IA_InventoryNavigate"), EKeys::Right},
			{TEXT("IA_InventoryNavigate"), EKeys::Left, EAxis::Negate},
			{TEXT("IA_InventoryNavigate"), EKeys::Up, EAxis::Swizzle},
			{TEXT("IA_InventoryNavigate"), EKeys::Down, EAxis::SwizzleNegate},
			{TEXT("IA_InventoryNavigate"), EKeys::Gamepad_Left2D},
			{TEXT("IA_InventoryNavigate"), EKeys::D},
			{TEXT("IA_InventoryNavigate"), EKeys::A, EAxis::Negate},
			{TEXT("IA_InventoryNavigate"), EKeys::W, EAxis::Swizzle},
			{TEXT("IA_InventoryNavigate"), EKeys::S, EAxis::SwizzleNegate},
			{TEXT("IA_InventoryConfirm"), EKeys::Gamepad_FaceButton_Bottom},
			{TEXT("IA_InventoryConfirm"), EKeys::Enter},
			{TEXT("IA_InventoryCancel"), EKeys::Gamepad_FaceButton_Right},
			{TEXT("IA_InventoryCancel"), EKeys::RightMouseButton},
			{TEXT("IA_InventorySwitchGrid"), EKeys::Gamepad_RightShoulder},
			{TEXT("IA_InventorySwitchGrid"), EKeys::Gamepad_LeftShoulder, EAxis::Negate},
			{TEXT("IA_InventoryTake"), EKeys::Gamepad_FaceButton_Left},
			{TEXT("IA_InventoryTake"), EKeys::E},
			{TEXT("IA_InventoryTakeAll"), EKeys::Gamepad_FaceButton_Top},
			{TEXT("IA_InventoryTakeAll"), EKeys::F},
			{TEXT("IA_InventoryRotate"), EKeys::Gamepad_RightTrigger},
			{TEXT("IA_InventoryRotate"), EKeys::Q},
			{TEXT("IA_InventoryDestroy"), EKeys::Gamepad_RightThumbstick},
			{TEXT("IA_InventoryDestroy"), EKeys::Delete}}};

		// Q / LB rotate / switch grids and B / right mouse deselect in the inventory: its context has a higher priority and
		// consumes them there.
		FGameInputContextDef Attack{EGameInputContext::Attack, TEXT("IMC_Attack"), {
			{TEXT("IA_PrimaryAttack"), EKeys::LeftMouseButton},
			{TEXT("IA_PrimaryAttack"), EKeys::Gamepad_RightTrigger},
			{TEXT("IA_Grenade"), EKeys::RightMouseButton},
			{TEXT("IA_Grenade"), EKeys::Gamepad_LeftTrigger},
			{TEXT("IA_Shield"), EKeys::Q},
			{TEXT("IA_Shield"), EKeys::Gamepad_LeftShoulder},
			{TEXT("IA_Sprint"), EKeys::LeftShift},
			{TEXT("IA_SprintToggle"), EKeys::Gamepad_LeftThumbstick},
			{TEXT("IA_Reload"), EKeys::R},
			{TEXT("IA_Reload"), EKeys::Gamepad_FaceButton_Right}}};

		// Pause menu and lobby station screens (GameLoop R4, R17): above the inventory, consumes up / down (+1 = down),
		// A / Enter, B / right mouse.
		FGameInputContextDef Dialog{EGameInputContext::Dialog, TEXT("IMC_Dialog"), {
			{TEXT("IA_DialogNavigate"), EKeys::Gamepad_DPad_Down},
			{TEXT("IA_DialogNavigate"), EKeys::Gamepad_DPad_Up, EAxis::Negate},
			{TEXT("IA_DialogNavigate"), EKeys::Down},
			{TEXT("IA_DialogNavigate"), EKeys::Up, EAxis::Negate},
			{TEXT("IA_DialogNavigate"), EKeys::S},
			{TEXT("IA_DialogNavigate"), EKeys::W, EAxis::Negate},
			{TEXT("IA_DialogConfirm"), EKeys::Gamepad_FaceButton_Bottom},
			{TEXT("IA_DialogConfirm"), EKeys::Enter},
			{TEXT("IA_DialogCancel"), EKeys::Gamepad_FaceButton_Right},
			{TEXT("IA_DialogCancel"), EKeys::RightMouseButton}}};

		return {Gameplay, Inventory, Attack, Dialog};
	}
}

FString GameInput::GetActionsFolder()
{
	return ContentLayout::GetSharedFolder(ContentLayout::Input, TEXT("Actions"));
}

FString GameInput::GetContextsFolder()
{
	return ContentLayout::GetSharedFolder(ContentLayout::Input, TEXT("Contexts"));
}

const TArray<FGameInputActionDef>& GameInput::GetActions()
{
	static const TArray<FGameInputActionDef> Actions = []
	{
		TArray<FGameInputActionDef> Result = GameInputPrivate::MakeActions();
		GameInputPrivate::MarkMappable(Result);
		return Result;
	}();
	return Actions;
}

const TArray<FGameInputContextDef>& GameInput::GetContexts()
{
	static const TArray<FGameInputContextDef> Contexts = GameInputPrivate::MakeContexts();
	return Contexts;
}

const FGameInputActionDef* GameInput::FindAction(const FName Name)
{
	return GetActions().FindByPredicate([Name](const FGameInputActionDef& Action) { return Action.Name == Name; });
}

const FGameInputContextDef& GameInput::GetContextDef(const EGameInputContext Context)
{
	const FGameInputContextDef* Def = GetContexts().FindByPredicate([Context](const FGameInputContextDef& Each) { return Each.Context == Context; });
	check(Def);
	return *Def;
}

FString GameInput::GetActionPath(const FGameInputActionDef& Action)
{
	return Action.ExistingPath ? FString(Action.ExistingPath)
		: FString::Printf(TEXT("%s/%s.%s"), *GetActionsFolder(), *Action.Name.ToString(), *Action.Name.ToString());
}

FString GameInput::GetContextPath(const FGameInputContextDef& Context)
{
	return FString::Printf(TEXT("%s/%s.%s"), *GetContextsFolder(), *Context.Name.ToString(), *Context.Name.ToString());
}

UInputAction* GameInput::LoadAction(const FName Name)
{
	const FGameInputActionDef* Def = FindAction(Name);
	UInputAction* Action = Def ? LoadObject<UInputAction>(nullptr, *GetActionPath(*Def)) : nullptr;
	UE_CLOG(!Action, LogTypicalShooter, Error, TEXT("GameInput: no input action %s (run -run=ApplyInputContent)"), *Name.ToString());
	return Action;
}

UInputMappingContext* GameInput::LoadContext(const EGameInputContext Context)
{
	const FGameInputContextDef& Def = GetContextDef(Context);
	UInputMappingContext* Asset = LoadObject<UInputMappingContext>(nullptr, *GetContextPath(Def));
	UE_CLOG(!Asset, LogTypicalShooter, Error, TEXT("GameInput: no mapping context %s (run -run=ApplyInputContent)"), *Def.Name.ToString());
	return Asset;
}

FName GameInput::GetMappingName(const FGameInputActionDef& Action)
{
	FString Name = Action.Name.ToString();
	Name.RemoveFromStart(TEXT("IA_"));
	return FName(Name);
}

namespace GameInputPrivate
{
	/** Index (= slot) of the action's first keyboard / mouse mapping among its mappings in the table. */
	const FGameInputMappingDef* FindKeyboardMapping(const FName Action, int32& OutSlot)
	{
		for (const FGameInputContextDef& Context : GameInput::GetContexts())
		{
			int32 Slot = 0;
			for (const FGameInputMappingDef& Mapping : Context.Mappings)
			{
				if (Mapping.Action != Action)
				{
					continue;
				}
				if (!Mapping.Key.IsGamepadKey())
				{
					OutSlot = Slot;
					return &Mapping;
				}
				++Slot;
			}
		}
		return nullptr;
	}
}

EPlayerMappableKeySlot GameInput::GetKeyboardSlot(const FName Action)
{
	int32 Slot = 0;
	return GameInputPrivate::FindKeyboardMapping(Action, Slot) ? static_cast<EPlayerMappableKeySlot>(Slot) : EPlayerMappableKeySlot::Unspecified;
}

FKey GameInput::GetDefaultKeyboardKey(const FName Action)
{
	int32 Slot = 0;
	const FGameInputMappingDef* Mapping = GameInputPrivate::FindKeyboardMapping(Action, Slot);
	return Mapping ? Mapping->Key : EKeys::Invalid;
}

void GameInput::ApplyAction(UInputAction& Action, const FGameInputActionDef& Def)
{
	Action.ValueType = Def.ValueType;
	UPlayerMappableKeySettings* Settings = nullptr;
	if (Def.bPlayerMappable)
	{
		Settings = NewObject<UPlayerMappableKeySettings>(&Action, TEXT("PlayerMappableKeySettings"));
		Settings->Name = GetMappingName(Def);
		Settings->DisplayName = Def.DisplayName;
		Settings->DisplayCategory = Def.Category;
	}
	// Protected on UInputAction; set through reflection (editor commandlet only).
	const FObjectProperty* Property = FindFProperty<FObjectProperty>(UInputAction::StaticClass(), TEXT("PlayerMappableKeySettings"));
	check(Property);
	Property->SetObjectPropertyValue_InContainer(&Action, Settings);
}

void GameInput::FillContext(UInputMappingContext& Context, const FGameInputContextDef& Def, const TFunctionRef<const UInputAction*(FName)> FindActionAsset)
{
	Context.UnmapAll();
	for (const FGameInputMappingDef& Mapping : Def.Mappings)
	{
		const UInputAction* Action = FindActionAsset(Mapping.Action);
		if (!Action)
		{
			continue;
		}
		FEnhancedActionKeyMapping& KeyMapping = Context.MapKey(Action, Mapping.Key);
		if (Mapping.Axis == EGameInputAxis::Swizzle || Mapping.Axis == EGameInputAxis::SwizzleNegate)
		{
			KeyMapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(&Context));
		}
		if (Mapping.Axis == EGameInputAxis::Negate || Mapping.Axis == EGameInputAxis::SwizzleNegate)
		{
			KeyMapping.Modifiers.Add(NewObject<UInputModifierNegate>(&Context));
		}
	}
}

#undef LOCTEXT_NAMESPACE

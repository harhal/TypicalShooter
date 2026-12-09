#include "Input/GameInputBindings.h"

#include "EnhancedInputSubsystems.h"
#include "GameplayTagContainer.h"
#include "Input/GameInputDefinitions.h"
#include "InputMappingContext.h"
#include "TypicalShooter.h"
#include "UserSettings/EnhancedInputUserSettings.h"

void GameInputBindings::RegisterContexts(UEnhancedInputLocalPlayerSubsystem& Subsystem)
{
	UEnhancedInputUserSettings* Settings = Subsystem.GetUserSettings();
	if (!Settings)
	{
		return;
	}
	for (const FGameInputContextDef& Def : GameInput::GetContexts())
	{
		if (const UInputMappingContext* Context = GameInput::LoadContext(Def.Context))
		{
			Settings->RegisterInputMappingContext(Context);
		}
	}
}

TArray<FGameInputBinding> GameInputBindings::GetKeyboardBindings(const UEnhancedInputUserSettings& Settings)
{
	const UEnhancedPlayerMappableKeyProfile* Profile = Settings.GetActiveKeyProfile();
	TArray<FGameInputBinding> Bindings;
	for (const FGameInputActionDef& Def : GameInput::GetActions())
	{
		if (!Def.bPlayerMappable)
		{
			continue;
		}
		FGameInputBinding& Binding = Bindings.AddDefaulted_GetRef();
		Binding.Action = Def.Name;
		Binding.MappingName = GameInput::GetMappingName(Def);
		Binding.DisplayName = Def.DisplayName;
		Binding.Category = Def.Category;
		Binding.DefaultKey = GameInput::GetDefaultKeyboardKey(Def.Name);
		Binding.Key = Binding.DefaultKey;

		FMapPlayerKeyArgs Args;
		Args.MappingName = Binding.MappingName;
		Args.Slot = GameInput::GetKeyboardSlot(Def.Name);
		if (const FPlayerKeyMapping* Mapping = Profile ? Profile->FindKeyMapping(Args) : nullptr)
		{
			Binding.Key = Mapping->GetCurrentKey();
		}
	}
	return Bindings;
}

bool GameInputBindings::CanBindKey(const FKey& Key)
{
	return Key.IsValid() && !Key.IsGamepadKey() && !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D()
		&& Key != EKeys::Escape && !Key.IsTouch();
}

bool GameInputBindings::Rebind(UEnhancedInputUserSettings& Settings, const FName Action, const FKey& Key)
{
	const FGameInputActionDef* Def = GameInput::FindAction(Action);
	if (!Def || !Def->bPlayerMappable || !CanBindKey(Key))
	{
		return false;
	}
	FMapPlayerKeyArgs Args;
	Args.MappingName = GameInput::GetMappingName(*Def);
	Args.Slot = GameInput::GetKeyboardSlot(Action);
	Args.NewKey = Key;
	FGameplayTagContainer Failure;
	Settings.MapPlayerKey(Args, Failure);
	if (!Failure.IsEmpty())
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("GameInputBindings: rebinding %s to %s failed: %s"), *Action.ToString(),
			*Key.ToString(), *Failure.ToStringSimple());
		return false;
	}
	Settings.SaveSettings();
	return true;
}

void GameInputBindings::ResetAll(UEnhancedInputUserSettings& Settings)
{
	FGameplayTagContainer Failure;
	Settings.ResetKeyProfileIdToDefault(Settings.GetActiveKeyProfileId(), Failure);
	Settings.SaveSettings();
}

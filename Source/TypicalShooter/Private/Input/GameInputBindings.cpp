#include "Input/GameInputBindings.h"

#include "EnhancedInputSubsystems.h"
#include "GameplayTagContainer.h"
#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PlayerMappableKeySettings.h"
#include "TypicalShooter.h"
#include "UserSettings/EnhancedInputUserSettings.h"

void GameInputBindings::RegisterContexts(UEnhancedInputLocalPlayerSubsystem& Subsystem)
{
	UEnhancedInputUserSettings* Settings = Subsystem.GetUserSettings();
	if (!Settings)
	{
		return;
	}
	for (const EGameInputContext Each : GameInput::GetContexts())
	{
		if (const UInputMappingContext* Context = GameInput::LoadContext(Each))
		{
			Settings->RegisterInputMappingContext(Context);
		}
	}
}

TArray<FGameInputBinding> GameInputBindings::GetKeyboardBindings(const UEnhancedInputUserSettings& Settings)
{
	const UEnhancedPlayerMappableKeyProfile* Profile = Settings.GetActiveKeyProfile();
	TArray<FGameInputBinding> Bindings;
	for (const UInputAction* Action : GameInput::GetMappableActions())
	{
		const UPlayerMappableKeySettings* KeySettings = Action->GetPlayerMappableKeySettings();
		FGameInputBinding& Binding = Bindings.AddDefaulted_GetRef();
		Binding.Action = Action->GetFName();
		Binding.MappingName = KeySettings->Name;
		Binding.DisplayName = KeySettings->DisplayName;
		Binding.Category = KeySettings->DisplayCategory;
		Binding.DefaultKey = GameInput::GetDefaultKeyboardKey(Binding.Action);
		Binding.Key = Binding.DefaultKey;

		FMapPlayerKeyArgs Args;
		Args.MappingName = Binding.MappingName;
		Args.Slot = GameInput::GetKeyboardSlot(Binding.Action);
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
	const UInputAction* Asset = GameInput::LoadAction(Action);
	const FName MappingName = Asset ? GameInput::GetMappingName(*Asset) : NAME_None;
	if (MappingName.IsNone() || !CanBindKey(Key))
	{
		return false;
	}
	FMapPlayerKeyArgs Args;
	Args.MappingName = MappingName;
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

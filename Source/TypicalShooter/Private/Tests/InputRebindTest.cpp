// Keyboard rebinding (InventoryUI R-I2): in PIE the player's key for an action replaces its default in the control
// mappings, other actions on the same default key keep it, the choice is saved in the local player's slot, and a reset
// restores the defaults (also in the save). The test leaves the defaults saved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Input/GameInputBindings.h"
#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Tests/TestMaps.h"

namespace InputRebindTest
{
	struct FState
	{
		TWeakObjectPtr<ULocalPlayer> LocalPlayer;
		double WaitStarted = 0.0;

		UEnhancedInputLocalPlayerSubsystem* GetSubsystem() const
		{
			return LocalPlayer.IsValid() ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
		}
		UEnhancedInputUserSettings* GetSettings() const
		{
			const UEnhancedInputLocalPlayerSubsystem* Subsystem = GetSubsystem();
			return Subsystem ? Subsystem->GetUserSettings() : nullptr;
		}
		bool TryResolve()
		{
			const UWorld* World = PIETestWorld::FindAuthority();
			const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
			LocalPlayer = Controller && Controller->GetPawn() ? Controller->GetLocalPlayer() : nullptr;
			return GetSettings() != nullptr;
		}
		bool IsMapped(const FName Action, const FKey& Key) const
		{
			return GetSubsystem()->QueryKeysMappedToAction(GameInput::LoadAction(Action)).Contains(Key);
		}
		/** The action's key as saved: a fresh settings object loaded from the slot. */
		FKey GetSavedKey(const FName Action) const
		{
			const UEnhancedInputUserSettings* Saved = UEnhancedInputUserSettings::LoadOrCreateSettings(LocalPlayer.Get());
			for (const FGameInputBinding& Binding : GameInputBindings::GetKeyboardBindings(*Saved))
			{
				if (Binding.Action == Action)
				{
					return Binding.Key;
				}
			}
			return EKeys::Invalid;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputBindableKeysTest, "TypicalShooter.Input.BindableKeys",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInputBindableKeysTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("a keyboard key"), GameInputBindings::CanBindKey(EKeys::T));
	TestTrue(TEXT("a mouse button"), GameInputBindings::CanBindKey(EKeys::ThumbMouseButton));
	TestFalse(TEXT("a gamepad button"), GameInputBindings::CanBindKey(EKeys::Gamepad_FaceButton_Bottom));
	TestFalse(TEXT("the mouse axis"), GameInputBindings::CanBindKey(EKeys::MouseX));
	TestFalse(TEXT("Escape"), GameInputBindings::CanBindKey(EKeys::Escape));
	// The keyboard slot = the index of the keyboard mapping among the action's mappings in its context (gamepad ones count).
	if (const UInputMappingContext* Inventory = GameInput::LoadContext(EGameInputContext::Inventory))
	{
		int32 Slot = 0;
		for (const FEnhancedActionKeyMapping& Mapping : Inventory->GetMappings())
		{
			if (Mapping.Action && Mapping.Action->GetFName() == TEXT("IA_InventoryTake"))
			{
				if (!Mapping.Key.IsGamepadKey())
				{
					break;
				}
				++Slot;
			}
		}
		TestEqual(TEXT("Take: keyboard slot counts the gamepad keys before it"), GameInput::GetKeyboardSlot(TEXT("IA_InventoryTake")),
			static_cast<EPlayerMappableKeySlot>(Slot));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputRebindTest, "TypicalShooter.Input.Rebind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FInputRebindTest::RunTest(const FString& Parameters)
{
	using namespace InputRebindTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	// Defaults come from the input assets (edited by hand); the test rebinds Cooling to a key none of them uses.
	const FKey Cooling = GameInput::GetDefaultKeyboardKey(TEXT("IA_CoolWeapon"));
	const FKey GamepadCooling = GameInput::FindGamepadKey(EGameInputContext::Attack, TEXT("IA_CoolWeapon"));
	const FKey Take = GameInput::GetDefaultKeyboardKey(TEXT("IA_InventoryTake"));
	const FKey NewKey = EKeys::F12;
	if (!TestTrue(TEXT("Cooling has keyboard and gamepad keys, Take a keyboard key"), Cooling.IsValid() && GamepadCooling.IsValid() && Take.IsValid())
		|| !TestTrue(TEXT("The new key is no default"), Cooling != NewKey && Take != NewKey))
	{
		return false;
	}
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, NewKey]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			UEnhancedInputUserSettings& Settings = *State->GetSettings();
			GameInputBindings::ResetAll(Settings);
			TestFalse(TEXT("a gamepad key is refused"), GameInputBindings::Rebind(Settings, TEXT("IA_CoolWeapon"), EKeys::Gamepad_FaceButton_Top));
			TestFalse(TEXT("an action that is not mappable is refused"), GameInputBindings::Rebind(Settings, TEXT("IA_InventoryNavigate"), NewKey));
			TestTrue(TEXT("Cooling -> the new key"), GameInputBindings::Rebind(Settings, TEXT("IA_CoolWeapon"), NewKey));
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("PIE did not provide a local player with Enhanced Input user settings within 20 s (bEnableUserSettings?)."));
			return true;
		}
		return false;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State, Cooling, GamepadCooling, Take, NewKey]()
	{
		if (!State->GetSettings())
		{
			return;
		}
		TestTrue(TEXT("Cooling is on the new key"), State->IsMapped(TEXT("IA_CoolWeapon"), NewKey));
		TestFalse(TEXT("Cooling is no longer on its default"), State->IsMapped(TEXT("IA_CoolWeapon"), Cooling));
		TestTrue(TEXT("Cooling keeps its gamepad key"), State->IsMapped(TEXT("IA_CoolWeapon"), GamepadCooling));
		// The inventory context is not applied while the inventory is closed: check its binding instead.
		TestEqual(TEXT("inventory Transfer keeps its key"), State->GetSavedKey(TEXT("IA_InventoryTake")), Take);
		TestEqual(TEXT("saved Cooling key"), State->GetSavedKey(TEXT("IA_CoolWeapon")), NewKey);
		GameInputBindings::ResetAll(*State->GetSettings());
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State, Cooling, NewKey]()
	{
		if (!State->GetSettings())
		{
			return;
		}
		TestTrue(TEXT("after the reset Cooling is on its default"), State->IsMapped(TEXT("IA_CoolWeapon"), Cooling));
		TestFalse(TEXT("after the reset Cooling is not on the new key"), State->IsMapped(TEXT("IA_CoolWeapon"), NewKey));
		TestEqual(TEXT("saved Cooling key after the reset"), State->GetSavedKey(TEXT("IA_CoolWeapon")), Cooling);
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif

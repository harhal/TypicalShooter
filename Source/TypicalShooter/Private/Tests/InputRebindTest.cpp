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
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "UserSettings/EnhancedInputUserSettings.h"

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
	TestEqual(TEXT("Reload: keyboard slot"), GameInput::GetKeyboardSlot(TEXT("IA_Reload")), EPlayerMappableKeySlot::First);
	TestEqual(TEXT("Take: keyboard slot after the gamepad key"), GameInput::GetKeyboardSlot(TEXT("IA_InventoryTake")), EPlayerMappableKeySlot::Second);
	TestEqual(TEXT("Take: default keyboard key"), GameInput::GetDefaultKeyboardKey(TEXT("IA_InventoryTake")), EKeys::E);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputRebindTest, "TypicalShooter.Input.Rebind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FInputRebindTest::RunTest(const FString& Parameters)
{
	using namespace InputRebindTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			UEnhancedInputUserSettings& Settings = *State->GetSettings();
			GameInputBindings::ResetAll(Settings);
			TestFalse(TEXT("a gamepad key is refused"), GameInputBindings::Rebind(Settings, TEXT("IA_Reload"), EKeys::Gamepad_FaceButton_Top));
			TestFalse(TEXT("an action that is not mappable is refused"), GameInputBindings::Rebind(Settings, TEXT("IA_InventoryNavigate"), EKeys::T));
			TestTrue(TEXT("Reload -> T"), GameInputBindings::Rebind(Settings, TEXT("IA_Reload"), EKeys::T));
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("PIE did not provide a local player with Enhanced Input user settings within 20 s (bEnableUserSettings?)."));
			return true;
		}
		return false;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->GetSettings())
		{
			return;
		}
		TestTrue(TEXT("Reload is on T"), State->IsMapped(TEXT("IA_Reload"), EKeys::T));
		TestFalse(TEXT("Reload is no longer on R"), State->IsMapped(TEXT("IA_Reload"), EKeys::R));
		TestTrue(TEXT("Reload keeps its gamepad key"), State->IsMapped(TEXT("IA_Reload"), EKeys::Gamepad_FaceButton_Right));
		// The inventory context is not applied while the inventory is closed: check its binding instead.
		TestEqual(TEXT("inventory Transfer stays on E"), State->GetSavedKey(TEXT("IA_InventoryTake")), EKeys::E);
		TestEqual(TEXT("saved Reload key"), State->GetSavedKey(TEXT("IA_Reload")), EKeys::T);
		GameInputBindings::ResetAll(*State->GetSettings());
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->GetSettings())
		{
			return;
		}
		TestTrue(TEXT("after the reset Reload is on R"), State->IsMapped(TEXT("IA_Reload"), EKeys::R));
		TestFalse(TEXT("after the reset Reload is not on T"), State->IsMapped(TEXT("IA_Reload"), EKeys::T));
		TestEqual(TEXT("saved Reload key after the reset"), State->GetSavedKey(TEXT("IA_Reload")), EKeys::R);
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif

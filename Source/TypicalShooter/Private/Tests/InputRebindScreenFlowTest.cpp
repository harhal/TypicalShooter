// The key bindings screen in the game (InventoryUI R-I2, I3): F1 opens it (cursor on, attacks ignored), a key pressed on
// a listening row rebinds the action for real, Reset restores it, F1 closes the screen and gives gameplay input back.
// Keys go through UGameViewportClient::InputKey (Enhanced Input), the panel gets its key as Slate would deliver it.
// A rendering editor saves Saved/Screenshots/WindowsEditor/InputRebindScreen.png (cooling on T, dodge listening).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Input/Events.h"
#include "Input/GameInputDefinitions.h"
#include "InputKeyEventArgs.h"
#include "Tests/AutomationEditorCommon.h"
#include "UnrealClient.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Slate/KeyBindingsPanel.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

namespace InputRebindScreenFlowTest
{
	struct FState
	{
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		double WaitStarted = 0.0;

		bool TryResolve()
		{
			UWorld* World = PIETestWorld::FindAuthority();
			Controller = World ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			return Controller.IsValid() && Controller->GetPawn() && Controller->GetLocalPlayer();
		}
		void SendKey(const FKey& Key) const
		{
			UGameViewportClient* ViewportClient = Controller->GetWorld()->GetGameViewport();
			const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
			ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, IE_Pressed, FPlatformTime::Cycles64()));
			ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, IE_Released, FPlatformTime::Cycles64()));
		}
		bool IsCoolingOn(const FKey& Key) const
		{
			const UEnhancedInputLocalPlayerSubsystem* Subsystem = Controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
			return Subsystem->QueryKeysMappedToAction(GameInput::LoadAction(TEXT("IA_CoolWeapon"))).Contains(Key);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputRebindScreenFlowTest, "TypicalShooter.Input.RebindScreenFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FInputRebindScreenFlowTest::RunTest(const FString& Parameters)
{
	using namespace InputRebindScreenFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			TestFalse(TEXT("closed at start"), State->Controller->IsKeyBindingsOpened());
			State->SendKey(InputTestKeys::Keyboard(TEXT("IA_KeyBindings")));
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("PIE did not provide a local player controller with a pawn within 20 s."));
			return true;
		}
		return false;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->Controller.IsValid())
		{
			return;
		}
		ATypicalShooterPlayerController& Controller = *State->Controller;
		TestTrue(TEXT("F1 opens the key bindings"), Controller.IsKeyBindingsOpened());
		TestTrue(TEXT("cursor shown"), Controller.ShouldShowMouseCursor());
		TestTrue(TEXT("gameplay input blocked"), Controller.IsGameInputBlocked());
		const TSharedPtr<SKeyBindingsPanel> Panel = Controller.GetKeyBindingsPanel();
		if (!TestTrue(TEXT("panel exists"), Panel.IsValid()))
		{
			return;
		}
		TestTrue(TEXT("panel lists the mappable actions"), Panel->GetRowCount() > 0);
		Panel->StartListening(TEXT("IA_CoolWeapon"));
		Panel->OnPreviewKeyDown(FGeometry(), FKeyEvent(EKeys::T, FModifierKeysState(), 0, false, 0, 0));
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->Controller.IsValid() || !State->Controller->GetKeyBindingsPanel())
		{
			return;
		}
		TestTrue(TEXT("Cooling rebound to T"), State->IsCoolingOn(EKeys::T));
		TestEqual(TEXT("row shows T"), State->Controller->GetKeyBindingsPanel()->GetKeyText(TEXT("IA_CoolWeapon")).ToString(), EKeys::T.GetDisplayName().ToString());
		State->Controller->GetKeyBindingsPanel()->StartListening(TEXT("IA_Dodge"));
		FScreenshotRequest::RequestScreenshot(TEXT("InputRebindScreen"), true, false);
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (State->Controller.IsValid() && State->Controller->GetKeyBindingsPanel())
		{
			State->Controller->GetKeyBindingsPanel()->Reset();
		}
	}, 1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->Controller.IsValid())
		{
			return;
		}
		TestTrue(TEXT("Reset: cooling back on its default key"), State->IsCoolingOn(GameInput::GetDefaultKeyboardKey(TEXT("IA_CoolWeapon"))));
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_KeyBindings")));
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->Controller.IsValid())
		{
			return;
		}
		TestFalse(TEXT("F1 closes the key bindings"), State->Controller->IsKeyBindingsOpened());
		TestFalse(TEXT("cursor hidden again"), State->Controller->ShouldShowMouseCursor());
		TestFalse(TEXT("gameplay input back"), State->Controller->IsGameInputBlocked());
	}, 0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif

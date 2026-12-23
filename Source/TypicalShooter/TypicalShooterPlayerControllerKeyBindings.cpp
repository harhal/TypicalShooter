// ATypicalShooterPlayerController: the key bindings screen (Docs/Features/InventoryUI.md, R-I2 / I3). A Slate panel
// added to the player's viewport, fed by GameInputBindings over the local player's Enhanced Input user settings.

#include "TypicalShooterPlayerController.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Input/GameInputBindings.h"
#include "TypicalShooter.h"
#include "UI/Slate/KeyBindingsPanel.h"
#include "UI/Style/HudStyleSettings.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Widgets/Layout/SBox.h"

namespace TypicalShooterPlayerControllerKeyBindingsPrivate
{
	UEnhancedInputUserSettings* GetUserSettings(const ULocalPlayer* LocalPlayer)
	{
		const UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
		return Subsystem ? Subsystem->GetUserSettings() : nullptr;
	}
}

void ATypicalShooterPlayerController::ToggleKeyBindings()
{
	if (IsKeyBindingsOpened())
	{
		CloseKeyBindings();
	}
	else
	{
		OpenKeyBindings();
	}
}

void ATypicalShooterPlayerController::OpenKeyBindings()
{
	using namespace TypicalShooterPlayerControllerKeyBindingsPrivate;
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (IsKeyBindingsOpened() || !Viewport || !GetUserSettings(LocalPlayer))
	{
		return;
	}
	const TWeakObjectPtr<ULocalPlayer> WeakPlayer = LocalPlayer;
	const TWeakObjectPtr<ATypicalShooterPlayerController> WeakThis = this;
	KeyBindingsPanel = SNew(SKeyBindingsPanel)
		.GetBindings([WeakPlayer]
		{
			const UEnhancedInputUserSettings* Settings = GetUserSettings(WeakPlayer.Get());
			return Settings ? GameInputBindings::GetKeyboardBindings(*Settings) : TArray<FGameInputBinding>();
		})
		.OnRebind([WeakPlayer](const FName Action, const FKey& Key)
		{
			UEnhancedInputUserSettings* Settings = GetUserSettings(WeakPlayer.Get());
			return Settings && GameInputBindings::Rebind(*Settings, Action, Key);
		})
		.OnReset([WeakPlayer]
		{
			if (UEnhancedInputUserSettings* Settings = GetUserSettings(WeakPlayer.Get()))
			{
				GameInputBindings::ResetAll(*Settings);
			}
		})
		.OnClose([WeakThis]
		{
			if (WeakThis.IsValid())
			{
				WeakThis->CloseKeyBindings();
			}
		});
	KeyBindingsOverlay = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			KeyBindingsPanel.ToSharedRef()
		];
	Viewport->AddViewportWidgetForPlayer(LocalPlayer, KeyBindingsOverlay.ToSharedRef(), GetDefault<UHudStyleSettings>()->KeyBindingsLayer);

	ApplyInputMode(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetWidgetToFocus(KeyBindingsPanel);
	SetInputMode(InputMode);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: opened key bindings"), *GetName());
}

void ATypicalShooterPlayerController::CloseKeyBindings()
{
	if (!IsKeyBindingsOpened())
	{
		return;
	}
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && KeyBindingsOverlay.IsValid())
	{
		Viewport->RemoveViewportWidgetForPlayer(GetLocalPlayer(), KeyBindingsOverlay.ToSharedRef());
	}
	KeyBindingsOverlay.Reset();
	KeyBindingsPanel.Reset();
	ApplyInputMode(bInventoryOpened);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: closed key bindings"), *GetName());
}

void ATypicalShooterPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseKeyBindings();
	Super::EndPlay(EndPlayReason);
}

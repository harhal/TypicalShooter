#include "Interaction/InteractionKeyHint.h"

#include "Engine/LocalPlayer.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Input/GameInputDefinitions.h"

FText InteractionKeyHint::Label(const EHardwareDevicePrimaryType LastUsedDevice)
{
	const bool bGamepad = LastUsedDevice == EHardwareDevicePrimaryType::Gamepad;
	return GameInput::GetKeyLabel(GameInput::FindKeyInAnyContext(GameInput::GetActionName(EGameInputAction::Interact), bGamepad));
}

EHardwareDevicePrimaryType InteractionKeyHint::LastUsedDevice(const APlayerController* Player)
{
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	const UInputDeviceSubsystem* Devices = UInputDeviceSubsystem::Get();
	if (!LocalPlayer || !Devices)
	{
		return EHardwareDevicePrimaryType::Unspecified;
	}
	return Devices->GetMostRecentlyUsedHardwareDevice(LocalPlayer->GetPlatformUserId()).PrimaryDeviceType;
}

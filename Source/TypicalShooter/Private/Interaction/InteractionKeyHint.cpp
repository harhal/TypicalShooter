#include "Interaction/InteractionKeyHint.h"

#include "Engine/LocalPlayer.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GameFramework/PlayerController.h"

FText InteractionKeyHint::Label(const EHardwareDevicePrimaryType LastUsedDevice)
{
	return LastUsedDevice == EHardwareDevicePrimaryType::Gamepad
		? NSLOCTEXT("TypicalShooter", "InteractKeyGamepad", "X")
		: NSLOCTEXT("TypicalShooter", "InteractKeyKeyboard", "E");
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

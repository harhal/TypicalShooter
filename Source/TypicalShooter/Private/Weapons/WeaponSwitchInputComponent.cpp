#include "Weapons/WeaponSwitchInputComponent.h"

#include "EnhancedInputComponent.h"
#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "TypicalShooterPlayerController.h"
#include "Weapons/ActiveWeaponComponent.h"

UWeaponSwitchInputComponent::UWeaponSwitchInputComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponSwitchInputComponent::BindInput(UEnhancedInputComponent& Input)
{
	const EGameInputAction Picks[] = { EGameInputAction::Weapon1, EGameInputAction::Weapon2, EGameInputAction::Weapon3 };
	for (int32 Position = 0; Position < UE_ARRAY_COUNT(Picks); ++Position)
	{
		Input.BindAction(GameInput::LoadAction(Picks[Position]), ETriggerEvent::Started, this, &ThisClass::HandlePick, Position);
	}
	Input.BindAction(GameInput::LoadAction(EGameInputAction::WeaponWheel), ETriggerEvent::Started, this, &ThisClass::HandleWheel);
}

void UWeaponSwitchInputComponent::HandlePick(const int32 Position)
{
	UActiveWeaponComponent* Weapons = GetOwner()->FindComponentByClass<UActiveWeaponComponent>();
	if (Weapons && !IsBlocked())
	{
		Weapons->SelectAt(Position);
	}
}

void UWeaponSwitchInputComponent::HandleWheel(const FInputActionValue& Value)
{
	const float Direction = Value.Get<float>();
	UActiveWeaponComponent* Weapons = GetOwner()->FindComponentByClass<UActiveWeaponComponent>();
	if (Weapons && !FMath::IsNearlyZero(Direction) && !IsBlocked())
	{
		Weapons->Step(Direction > 0.f ? 1 : -1);
	}
}

bool UWeaponSwitchInputComponent::IsBlocked() const
{
	const ATypicalShooterPlayerController* Controller = GetOwner()->GetInstigatorController<ATypicalShooterPlayerController>();
	return Controller && Controller->IsGameInputBlocked();
}

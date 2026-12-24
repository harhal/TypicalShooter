#include "Shooting/AttackInputComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Shooting/AttackGameplayAbility.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "TypicalShooterPlayerController.h"

UAttackInputComponent::UAttackInputComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAttackInputComponent::BindInput(UEnhancedInputComponent& Input)
{
	CreateInput();
	const auto Bind = [this, &Input](const UInputAction* Action, const EAttackInputID Id)
	{
		Input.BindAction(Action, ETriggerEvent::Started, this, &UAttackInputComponent::HandlePressed, Id);
		Input.BindAction(Action, ETriggerEvent::Completed, this, &UAttackInputComponent::HandleReleased, Id);
	};
	Bind(PrimaryAction, EAttackInputID::PrimaryAttack);
	Bind(GrenadeAction, EAttackInputID::Grenade);
	Bind(ShieldAction, EAttackInputID::Shield);
	Bind(SprintAction, EAttackInputID::Sprint);
	Input.BindAction(PrimaryAction, ETriggerEvent::Triggered, this, &UAttackInputComponent::HandlePrimaryHeld);
	Input.BindAction(SprintToggleAction, ETriggerEvent::Started, this, &UAttackInputComponent::HandleSprintToggle);
	Input.BindAction(ReloadAction, ETriggerEvent::Started, this, &UAttackInputComponent::HandleReload);
	AddMappingContext();
}

void UAttackInputComponent::CreateInput()
{
	if (MappingContext)
	{
		return;
	}
	// The game's input assets (GameInput, InventoryUI R-I1).
	PrimaryAction = GameInput::LoadAction(EGameInputAction::PrimaryAttack);
	GrenadeAction = GameInput::LoadAction(EGameInputAction::Grenade);
	ShieldAction = GameInput::LoadAction(EGameInputAction::Shield);
	SprintAction = GameInput::LoadAction(EGameInputAction::Sprint);
	SprintToggleAction = GameInput::LoadAction(EGameInputAction::SprintToggle);
	ReloadAction = GameInput::LoadAction(EGameInputAction::Reload);
	MappingContext = GameInput::LoadContext(EGameInputContext::Attack);
}

void UAttackInputComponent::AddMappingContext() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = Controller
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr;
	if (Subsystem)
	{
		Subsystem->AddMappingContext(MappingContext, MappingPriority);
	}
}

void UAttackInputComponent::HandlePressed(const EAttackInputID Id)
{
	if (Id == EAttackInputID::PrimaryAttack)
	{
		bWeaponWasLoaded = IsWeaponLoaded();
	}
	UAbilitySystemComponent* Asc = GetAbilitySystem();
	if (Asc && !IsGameInputBlocked())
	{
		Asc->AbilityLocalInputPressed(static_cast<int32>(Id));
	}
}

void UAttackInputComponent::HandleReleased(const EAttackInputID Id)
{
	UAbilitySystemComponent* Asc = GetAbilitySystem();
	if (!Asc)
	{
		return;
	}
	Asc->AbilityLocalInputReleased(static_cast<int32>(Id));
	if (Asc->IsOwnerActorAuthoritative())
	{
		return;
	}
	// GAS sends the release only for an ability active on this client; a server-only one (the attacks) never is, so
	// the server would keep the input held and keep firing.
	for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
	{
		if (Spec.InputID == static_cast<int32>(Id) && Spec.Ability && Spec.Ability->bReplicateInputDirectly && !Spec.IsActive())
		{
			Asc->ServerSetInputReleased(Spec.Handle);
		}
	}
}

void UAttackInputComponent::HandlePrimaryHeld()
{
	// The attack ends on an empty magazine (and may be taken away while it reloads): a button still held when the weapon
	// is loaded again presses it anew. Decided from what the owner sees, so it works on a client too.
	const bool bLoaded = IsWeaponLoaded();
	if (bLoaded && !bWeaponWasLoaded)
	{
		HandlePressed(EAttackInputID::PrimaryAttack);
	}
	bWeaponWasLoaded = bLoaded;
}

bool UAttackInputComponent::IsWeaponLoaded() const
{
	const UAbilitySystemComponent* Asc = GetAbilitySystem();
	if (!Asc)
	{
		return false;
	}
	for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
	{
		if (Spec.InputID == static_cast<int32>(EAttackInputID::PrimaryAttack))
		{
			return UAttackGameplayAbility::HasRounds(Spec.SourceObject.Get());
		}
	}
	return false;
}

void UAttackInputComponent::HandleReload()
{
	UReceiverChargeComponent* Charge = GetOwner() ? GetOwner()->FindComponentByClass<UReceiverChargeComponent>() : nullptr;
	if (Charge && !IsGameInputBlocked())
	{
		Charge->RequestReloadFromOwner();
	}
}

void UAttackInputComponent::HandleSprintToggle()
{
	UAbilitySystemComponent* Asc = GetAbilitySystem();
	const FGameplayAbilitySpec* Spec = Asc ? Asc->FindAbilitySpecFromInputID(static_cast<int32>(EAttackInputID::Sprint)) : nullptr;
	if (Spec && Spec->IsActive())
	{
		HandleReleased(EAttackInputID::Sprint);
	}
	else
	{
		HandlePressed(EAttackInputID::Sprint);
	}
}

UAbilitySystemComponent* UAttackInputComponent::GetAbilitySystem() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

bool UAttackInputComponent::IsGameInputBlocked() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const ATypicalShooterPlayerController* Controller = Pawn ? Cast<ATypicalShooterPlayerController>(Pawn->GetController()) : nullptr;
	return Controller && Controller->IsGameInputBlocked();
}

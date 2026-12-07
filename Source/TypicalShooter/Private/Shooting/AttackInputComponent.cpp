#include "Shooting/AttackInputComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "TypicalShooterPlayerController.h"

namespace AttackInputComponentPrivate
{
	UInputAction* MakeAction(UObject* Outer, const FName Name)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name, RF_Transient);
		Action->ValueType = EInputActionValueType::Boolean;
		return Action;
	}
}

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
	Input.BindAction(SprintToggleAction, ETriggerEvent::Started, this, &UAttackInputComponent::HandleSprintToggle);
	Input.BindAction(ReloadAction, ETriggerEvent::Started, this, &UAttackInputComponent::HandleReload);
	AddMappingContext();
}

void UAttackInputComponent::CreateInput()
{
	using namespace AttackInputComponentPrivate;
	if (MappingContext)
	{
		return;
	}
	PrimaryAction = MakeAction(this, TEXT("IA_PrimaryAttack_Generated"));
	GrenadeAction = MakeAction(this, TEXT("IA_Grenade_Generated"));
	ShieldAction = MakeAction(this, TEXT("IA_Shield_Generated"));
	SprintAction = MakeAction(this, TEXT("IA_Sprint_Generated"));
	SprintToggleAction = MakeAction(this, TEXT("IA_SprintToggle_Generated"));
	ReloadAction = MakeAction(this, TEXT("IA_Reload_Generated"));

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Attack_Generated"), RF_Transient);
	MappingContext->MapKey(PrimaryAction, EKeys::LeftMouseButton);
	MappingContext->MapKey(PrimaryAction, EKeys::Gamepad_RightTrigger);
	MappingContext->MapKey(GrenadeAction, EKeys::RightMouseButton);
	MappingContext->MapKey(GrenadeAction, EKeys::Gamepad_LeftTrigger);
	// Q / LB rotate / switch grids in the inventory: its context has a higher priority and consumes them there.
	MappingContext->MapKey(ShieldAction, EKeys::Q);
	MappingContext->MapKey(ShieldAction, EKeys::Gamepad_LeftShoulder);
	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(SprintToggleAction, EKeys::Gamepad_LeftThumbstick);
	// R / B take the focused item / deselect in the inventory: its context consumes them there.
	MappingContext->MapKey(ReloadAction, EKeys::R);
	MappingContext->MapKey(ReloadAction, EKeys::Gamepad_FaceButton_Right);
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
	UAbilitySystemComponent* Asc = GetAbilitySystem();
	if (Asc && !IsInventoryOpen())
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

void UAttackInputComponent::HandleReload()
{
	UReceiverChargeComponent* Charge = GetOwner() ? GetOwner()->FindComponentByClass<UReceiverChargeComponent>() : nullptr;
	if (Charge && !IsInventoryOpen())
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

bool UAttackInputComponent::IsInventoryOpen() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const ATypicalShooterPlayerController* Controller = Pawn ? Cast<ATypicalShooterPlayerController>(Pawn->GetController()) : nullptr;
	return Controller && Controller->IsInventoryOpened();
}

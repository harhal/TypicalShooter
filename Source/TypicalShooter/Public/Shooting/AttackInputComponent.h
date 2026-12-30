// Attack controls of a player pawn, built in code (no assets yet): LMB / RT weapon, RMB / LT grenade, Q / LB shield,
// Left Shift (held) / L3 (toggle) sprint, Left Alt / RB dodge, R / B (held) weapon cooling
// and the reload of the old weapon receivers.
// Presses go to the pawn's ASC as ability input ids (EAttackInputID); ignored while the inventory screen is open.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Shooting/AttackTypes.h"
#include "AttackInputComponent.generated.h"

class UAbilitySystemComponent;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;

DECLARE_MULTICAST_DELEGATE_OneParam(FAttackPressedDelegate, EAttackInputID);

UCLASS(ClassGroup = (Shooting))
class TYPICALSHOOTER_API UAttackInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAttackInputComponent();

	/** Binds the attack actions and adds their mapping context for the pawn's local player. Call from SetupPlayerInputComponent. */
	void BindInput(UEnhancedInputComponent& Input);

	/** What the bound actions call: presses / releases the ability input Id on the pawn's ASC (also on the server when the
	 * pawn is a client's). */
	void HandlePressed(EAttackInputID Id);
	void HandleReleased(EAttackInputID Id);
	/** On the machine of the player, right before the abilities get the press; not while the game input is blocked. */
	FAttackPressedDelegate& GetPressedDelegate() { return PressedDelegate; }
	/** R / B: reloads a partly spent magazine (power sources R10), on the server. */
	void HandleReload();

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	int32 MappingPriority = 0;

private:
	void CreateInput();
	void AddMappingContext() const;
	/** Gamepad toggle: presses the sprint input when the sprint ability is inactive, releases it when active. */
	void HandleSprintToggle();
	/** Every frame the primary attack is held: presses it again once it can be used again (Shooting). */
	void HandlePrimaryHeld();
	/** The primary attack is granted and would activate: loaded, its slot not cooling down. */
	bool CanPressPrimary() const;
	bool bPrimaryWasReady = false;
	FAttackPressedDelegate PressedDelegate;
	UAbilitySystemComponent* GetAbilitySystem() const;
	/** The inventory or the key bindings screen is open (the controller says so): attack keys are ignored. */
	bool IsGameInputBlocked() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PrimaryAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GrenadeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShieldAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintToggleAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DodgeAction;
};

// Weapon keys of a player pawn (ItemUpgrades R16): 1 / 2 / 3 and the D-pad's left / up / right take the weapon at that place of
// the row, the wheel takes the next one.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponSwitchInputComponent.generated.h"

class UEnhancedInputComponent;
struct FInputActionValue;

UCLASS(ClassGroup = (Custom))
class TYPICALSHOOTER_API UWeaponSwitchInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponSwitchInputComponent();

	/** Call from SetupPlayerInputComponent; the controller adds the mapping context (Gameplay). */
	void BindInput(UEnhancedInputComponent& Input);

	/** What the bound actions call. Position: UActiveWeaponComponent::GetWeaponSlots. */
	void HandlePick(int32 Position);
	void HandleWheel(const FInputActionValue& Value);

private:
	/** A screen has the input. */
	bool IsBlocked() const;
};

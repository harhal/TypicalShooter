// Test-only abilities of the shield, the jump and the rebirth that remember their triggers.

#pragma once

#include "GameLoop/ItemRebirthAbility.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemAbilities/JumpGameplayAbility.h"
#include "Shield/ItemShieldAbility.h"
#include "TestSlotAbilities.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestTriggeredShieldAbility : public UItemShieldAbility
{
	GENERATED_BODY()

public:
	TArray<FItemTrigger> Triggers;

protected:
	virtual void OnTrigger_Implementation(const FItemTrigger& Trigger) override { Triggers.Add(Trigger); }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestTriggeredRebirthAbility : public UItemRebirthAbility
{
	GENERATED_BODY()

public:
	TArray<FItemTrigger> Triggers;

protected:
	virtual void OnTrigger_Implementation(const FItemTrigger& Trigger) override { Triggers.Add(Trigger); }
};

/** Landing, it fires every weapon linked to it to both sides. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestTriggeredJumpAbility : public UJumpGameplayAbility
{
	GENERATED_BODY()

public:
	TArray<FItemTrigger> Triggers;
	int32 LinkedShots = 0;

protected:
	virtual void OnTrigger_Implementation(const FItemTrigger& Trigger) override;
};

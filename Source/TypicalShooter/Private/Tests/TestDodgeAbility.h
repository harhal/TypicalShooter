// Test-only dodge with a speed of its own that remembers its triggers.

#pragma once

#include "ItemAbilities/DodgeGameplayAbility.h"
#include "ItemAbilities/ItemTrigger.h"
#include "TestDodgeAbility.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestDodgeAbility : public UDodgeGameplayAbility
{
	GENERATED_BODY()

public:
	UTestDodgeAbility()
	{
		Speed = 2000.f;
	}

	TArray<FItemTrigger> Triggers;

	/** Those of meeting enemies. */
	TArray<FItemTrigger> GetEnemyTriggers() const
	{
		return Triggers.FilterByPredicate([](const FItemTrigger& Trigger) { return Trigger.Target != nullptr; });
	}

protected:
	virtual void OnTrigger_Implementation(const FItemTrigger& Trigger) override { Triggers.Add(Trigger); }
};

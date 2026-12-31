// Test-only dodge with a speed of its own.

#pragma once

#include "ItemAbilities/DodgeGameplayAbility.h"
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
};

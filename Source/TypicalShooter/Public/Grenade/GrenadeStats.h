// The snapshot of a throw (receiver abilities R10, R14): the receiver base changed by the grenade stats, one crit roll.

#pragma once

#include "CoreMinimal.h"
#include "Grenade/GrenadeTypes.h"

class UAbilitySystemComponent;
struct FCharacterStatValues;

namespace GrenadeStats
{
	/** Grenade Damage scales the damage, Grenade Radius the radius; CritRandom01 (uniform 0..1) rolls the crit once. */
	TYPICALSHOOTER_API FGrenadeSnapshot MakeSnapshot(const FGrenadeParams& Params, const FCharacterStatValues& Bonuses, float CritRandom01);
	TYPICALSHOOTER_API FGrenadeSnapshot MakeSnapshot(const FGrenadeParams& Params, const UAbilitySystemComponent& Thrower, float CritRandom01);
}

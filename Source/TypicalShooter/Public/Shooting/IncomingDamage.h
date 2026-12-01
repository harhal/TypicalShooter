// What the target's own defences leave of a hit before it reaches health (receiver abilities R9, R18): passive armor
// for now; the shield will absorb first.

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotDamage.h"

class UAbilitySystemComponent;

namespace IncomingDamage
{
	/** Damage after the target's Armor stat: every type x (1 - Armor / (Armor + 100)). */
	TYPICALSHOOTER_API FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target);
}

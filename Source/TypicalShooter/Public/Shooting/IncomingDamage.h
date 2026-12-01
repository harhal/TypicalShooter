// What the target's own defences leave of a hit before it reaches health (receiver abilities R9, R18): a raised shield
// stops what it can, then passive armor reduces the rest.

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotDamage.h"

class UAbilitySystemComponent;

namespace IncomingDamage
{
	/** Damage after the shield of the target's owner (server: spends its capacity) and its Armor stat:
	 *  every type x (1 - Armor / (Armor + 100)). */
	TYPICALSHOOTER_API FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target);
}

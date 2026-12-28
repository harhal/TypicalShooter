// What the target's own defences leave of a hit before it reaches health (receiver abilities R9, R18; ItemUpgrades R23): a
// raised shield and the one in the shield slot stop what they can, then passive armor reduces the rest.

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotDamage.h"

class UAbilitySystemComponent;

namespace IncomingDamage
{
	/** Damage after the shields of the target's owner (server: spends the capacity, heats the slot) and its Armor stat:
	 *  every type x (1 - Armor / (Armor + 100)). */
	TYPICALSHOOTER_API FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target);
}

// The parameters of a shot from an item's build (ItemUpgrades R15): which property is which parameter is set in Project Settings
// -> Game -> Shooting. Character stats play no part (R30).

#pragma once

#include "CoreMinimal.h"
#include "Shooting/AttackTypes.h"

struct FItemBuildValues;

namespace ItemAttackStats
{
	/** A parameter whose property the item has not is the attack's default. Without the trait Piercing a shot stops in its first
	 *  target; with it and no damage loss of its own it loses nothing. */
	TYPICALSHOOTER_API FAttackStats Resolve(const FItemBuildValues& Values);
}

// The parameters of a shot from an item's build (ItemUpgrades R15): which property is which parameter is set in Project Settings
// -> Game -> Shooting. Character stats play no part (R30).

#pragma once

#include "CoreMinimal.h"
#include "Shooting/AttackTypes.h"
#include "Shooting/ShotExplosion.h"

struct FItemBuildValues;

namespace ItemAttackStats
{
	/** A parameter whose property the item has not is the attack's default. Without the trait Piercing a shot stops in its first
	 *  target; with it and no damage loss of its own it loses nothing. */
	TYPICALSHOOTER_API FAttackStats Resolve(const FItemBuildValues& Values);

	/** False if the item needs more power than it has: it does not fire (R48). */
	TYPICALSHOOTER_API bool HasRequiredPower(const FItemBuildValues& Values);

	/** What a hit pushes and stuns with (push and stun R14); none where the item has no such property. */
	TYPICALSHOOTER_API FHitPush ResolvePush(const FItemBuildValues& Values);

	/** The explosion of a shot: the item's explosion damage (physical), push, stun and radius, the behaviour of an upgrade or else Own. */
	TYPICALSHOOTER_API FShotExplosion ResolveExplosion(const FItemBuildValues& Values, const TInstancedStruct<FExplosionBehavior>& Own);
}

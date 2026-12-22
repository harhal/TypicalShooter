// How many shots of a setup's weapon kill an enemy (BalanceLab R4, R5, R7).

#pragma once

#include "CoreMinimal.h"

struct FBalanceEnemy;
struct FBalanceWeapon;
struct FCharacterStatValues;

/** Where the projectiles of one shot land. */
struct FBalanceShotHits
{
	int32 Body = 0;
	int32 Head = 0;

	/** Hitting of the weapon's projectiles hit (clamped), Head of them the head. */
	TYPICALSHOOTEREDITOR_API static FBalanceShotHits Make(const FBalanceWeapon& Weapon, int32 Hitting, int32 Head);
};

struct FBalanceShotsToKill
{
	int32 WithoutCrits = 0;
	/** Over many kills with rolled crits. */
	float Average = 0.f;
	/** 9 kills of 10 take at most this many shots. */
	int32 Worst10Percent = 0;
};

namespace BalanceKill
{
	/** Unset if the shots deal no damage. Crits are rolled per projectile from a fixed seed: the same input always gives
	 *  the same answer. */
	TYPICALSHOOTEREDITOR_API TOptional<FBalanceShotsToKill> GetShots(const FBalanceWeapon& Weapon, const FCharacterStatValues& Bonuses,
		const FBalanceEnemy& Enemy, const FBalanceShotHits& Hits);
}

// How many shots of a setup's weapon, or its grenades, kill an enemy and how long it takes (BalanceLab R4-R8).

#pragma once

#include "CoreMinimal.h"

struct FBalanceEnemy;
struct FBalanceWeapon;
struct FCharacterStatValues;
struct FGrenadeParams;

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
	/** All but the unluckiest kills (TailShare of UBalanceLabSettings) take at most this many shots. */
	int32 WorstTail = 0;
};

/** Seconds from the first shot to the killing one, every shot hitting. */
struct FBalanceTimeToKill
{
	float WithoutCrits = 0.f;
	float Average = 0.f;
	/** All but the unluckiest ones take at most this long. */
	float WorstTail = 0.f;
	/** Spent per kill on average: magazines, and charges of all sources feeding the weapon. */
	float Magazines = 0.f;
	float SourceCharges = 0.f;
};

namespace BalanceKill
{
	/** Unset if the shots deal no damage. Crits are rolled per projectile from a fixed seed: the same input always gives
	 *  the same answer. */
	TYPICALSHOOTEREDITOR_API TOptional<FBalanceShotsToKill> GetShots(const FBalanceWeapon& Weapon, const FCharacterStatValues& Bonuses,
		const FBalanceEnemy& Enemy, const FBalanceShotHits& Hits);

	/** The same kills as GetShots, timed by the weapon's bursts and reloads. */
	TYPICALSHOOTEREDITOR_API TOptional<FBalanceTimeToKill> GetTime(const FBalanceWeapon& Weapon, const FCharacterStatValues& Bonuses,
		const FBalanceEnemy& Enemy, const FBalanceShotHits& Hits);

	/** Grenades exploding at the enemy until it dies, without crits; unset if they deal no damage. */
	TYPICALSHOOTEREDITOR_API TOptional<int32> GetGrenades(const FGrenadeParams& Grenade, const FCharacterStatValues& Bonuses,
		const FBalanceEnemy& Enemy);
}

// How fast a group of enemies kills a player who stands still and does not answer (BalanceLab R9-R11).

#pragma once

#include "CoreMinimal.h"

struct FBalanceEnemy;
struct FBalanceSetupStats;

struct FBalanceSurvivalParams
{
	float PlayerHealth = 100.f;
	/** Share of the enemies' hits that reach the player, 0-1: rolled for every projectile, bite, blast, burn tick. */
	float EnemyAccuracy = 0.5f;
	bool bUseShield = true;
	/** Longer fights count as survived, seconds. */
	float MaxTime = 120.f;
};

/** Seconds until the player dies; unset = alive at MaxTime. */
struct FBalanceSurvival
{
	/** 1 fight of 10 ends this fast or faster. */
	TOptional<float> Worst10Percent;
	TOptional<float> Median;
	/** 9 fights of 10 end by this time. */
	TOptional<float> Best10Percent;
};

namespace BalanceSurvival
{
	/** Many fights with rolled hits from a fixed seed: the same input always gives the same answer. */
	TYPICALSHOOTEREDITOR_API FBalanceSurvival GetPlayerDeath(const FBalanceEnemy& Enemy, int32 Count, const FBalanceSetupStats& Setup,
		const FBalanceSurvivalParams& Params);
}

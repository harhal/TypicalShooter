// How fast a group of enemies kills a player who stands still and does not answer (BalanceLab R9-R11).

#pragma once

#include "BalanceLab/BalanceLabSettings.h"
#include "CoreMinimal.h"

struct FBalanceEnemy;
struct FBalanceSetupStats;

struct FBalanceSurvivalParams
{
	float PlayerHealth = UBalanceLabSettings::Get().PlayerHealth;
	/** Share of the enemies' hits that reach the player, 0-1: rolled for every projectile, bite, blast, burn tick. */
	float EnemyAccuracy = UBalanceLabSettings::Get().EnemyAccuracy;
	bool bUseShield = true;
	/** Longer fights count as survived, seconds. */
	float MaxTime = UBalanceLabSettings::Get().MaxSurvivalTime;
};

/** Seconds until the player dies; unset = alive at MaxTime. */
struct FBalanceSurvival
{
	/** The unluckiest fights (TailShare of UBalanceLabSettings) end this fast or faster. */
	TOptional<float> WorstTail;
	TOptional<float> Median;
	/** All but the luckiest ones end by this time. */
	TOptional<float> BestTail;
};

namespace BalanceSurvival
{
	/** Many fights with rolled hits from a fixed seed: the same input always gives the same answer. */
	TYPICALSHOOTEREDITOR_API FBalanceSurvival GetPlayerDeath(const FBalanceEnemy& Enemy, int32 Count, const FBalanceSetupStats& Setup,
		const FBalanceSurvivalParams& Params);
}

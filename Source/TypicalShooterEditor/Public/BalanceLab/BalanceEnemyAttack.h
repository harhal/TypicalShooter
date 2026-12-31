// Attack of an enemy class as the balance lab sees it (BalanceLab R12): a cycle repeated while the enemy may attack. A
// started cycle always runs to its end, as in the game (a burst, a lunge, a cast do not stop when the token is gone).

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotDamage.h"

class AEnemyCharacter;

struct FBalanceAttackCycle
{
	/** Of every hit. */
	FShotDamage Damage;
	/** Seconds from the start of the cycle; may go on after Length (a burning mark). Empty = deals no damage itself. */
	TArray<float> HitTimes;
	/** What the attack leaves burning on the floor (a pool of plasma): its damage of every step and their times, from the start of the cycle. */
	FShotDamage BurnDamage;
	TArray<float> BurnTimes;
	/** Seconds until the enemy can start the next cycle. */
	float Length = 0.f;
	/** From this moment on the death of the enemy does not stop the hits (a mark that burns by itself). */
	float CommitTime = UE_BIG_NUMBER;
	/** The enemy dies with its hit (a kamikaze). */
	bool bOnce = false;
};

namespace BalanceEnemyAttacks
{
	/** Cycle of Defaults' class at Level against a player who stands still within its reach. */
	FBalanceAttackCycle Resolve(const AEnemyCharacter& Defaults, int32 Level);
}

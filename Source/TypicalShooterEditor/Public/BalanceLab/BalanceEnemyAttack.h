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
	/** Seconds until the enemy can start the next cycle. */
	float Length = 0.f;
	/** The enemy dies with the last hit (a kamikaze). */
	bool bOnce = false;
};

namespace BalanceEnemyAttacks
{
	/** Cycle of Defaults' class at Level against a player who stands still within its reach. */
	FBalanceAttackCycle Resolve(const AEnemyCharacter& Defaults, int32 Level);
}

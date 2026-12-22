// An enemy class at a level as the balance lab sees it (BalanceLab R4): read from the class defaults, grown by the
// project's enemy level curves.

#pragma once

#include "BalanceLab/BalanceEnemyAttack.h"
#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class AEnemyCharacter;

struct FBalanceEnemy
{
	int32 Level = 1;
	float Health = 0.f;
	/** Damage multiplier of a hit in the head weak spot (the drone's is its tank). */
	float HeadMultiplier = 1.f;
	FBalanceAttackCycle Attack;
	/** It also does something the lab does not count: hacks a slot, protects allies, summons (R12). */
	bool bHasUncountedEffects = false;
};

namespace BalanceEnemies
{
	TYPICALSHOOTEREDITOR_API FBalanceEnemy Resolve(const TSubclassOf<AEnemyCharacter>& EnemyClass, int32 Level);
}

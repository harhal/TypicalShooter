// Shots, time and grenades a setup needs for every enemy class of the game (BalanceLab R8).

#pragma once

#include "BalanceLab/BalanceKill.h"
#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class AEnemyCharacter;
struct FBalanceSetupStats;

struct FBalanceKillRow
{
	FText Enemy;
	float Health = 0.f;
	/** Unset = the setup has no weapon, or it deals no damage. */
	TOptional<FBalanceShotsToKill> Body;
	TOptional<FBalanceShotsToKill> Head;
	TOptional<FBalanceTimeToKill> BodyTime;
	TOptional<FBalanceTimeToKill> HeadTime;
	TOptional<int32> Grenades;
};

namespace BalanceKillTable
{
	/** Blueprints of enemies in the project, by name. */
	TYPICALSHOOTEREDITOR_API TArray<TSubclassOf<AEnemyCharacter>> FindEnemyClasses();

	/** Pellets = projectiles of a shot that hit, 0 = all (R7). */
	TYPICALSHOOTEREDITOR_API TArray<FBalanceKillRow> Make(TConstArrayView<TSubclassOf<AEnemyCharacter>> Classes, int32 Level,
		const FBalanceSetupStats& Setup, int32 Pellets);
}

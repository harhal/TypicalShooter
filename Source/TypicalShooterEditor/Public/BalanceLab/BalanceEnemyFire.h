// Shots of a group of enemies attacking one player (BalanceLab R10): only holders of the group's attack tokens fire.

#pragma once

#include "BalanceLab/BalanceWeaponClock.h"
#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyTokenPool.h"

struct FBalanceEnemy;

/** Count enemies of one kind, all seeing the player and in the player's view. */
class TYPICALSHOOTEREDITOR_API FBalanceEnemyFire
{
public:
	FBalanceEnemyFire(const FBalanceEnemy& Enemy, int32 Count);

	/** Times of the shots of the next token update interval, in order. */
	TArray<float> Advance();

	/** Everything before this time has been fired. */
	float GetTime() const { return Time; }

private:
	void UpdateTokens();

	int32 Level;
	float Time = 0.f;
	FEnemyTokenPool Tokens;
	/** One per enemy, its index is the enemy's token id. */
	TArray<FBalanceWeaponClock> Clocks;
};

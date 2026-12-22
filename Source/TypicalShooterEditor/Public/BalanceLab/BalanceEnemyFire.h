// Hits of a group of enemies attacking one player (BalanceLab R10): only holders of the group's attack tokens start attacks.

#pragma once

#include "BalanceLab/BalanceEnemyAttack.h"
#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyTokenPool.h"

struct FBalanceEnemy;

/** Count enemies of one kind, all seeing the player and in the player's view. */
class TYPICALSHOOTEREDITOR_API FBalanceEnemyFire
{
public:
	FBalanceEnemyFire(const FBalanceEnemy& Enemy, int32 Count);

	/** Times of the hits of the next token update interval, in order. */
	TArray<float> Advance();

	/** Every hit before this time has been given out. */
	float GetTime() const { return Time; }

private:
	struct FMember
	{
		/** Earliest start of its next attack. */
		float ReadyTime = 0.f;
		/** It blows itself up then. */
		float DeathTime = UE_BIG_NUMBER;
	};

	void UpdateTokens();
	void StartAttacks(FMember& Member, float End);

	FBalanceAttackCycle Attack;
	int32 Level;
	float Time = 0.f;
	FEnemyTokenPool Tokens;
	/** The index is the enemy's token id. */
	TArray<FMember> Members;
	/** Of started attacks, not given out yet. */
	TArray<float> PendingHits;
};

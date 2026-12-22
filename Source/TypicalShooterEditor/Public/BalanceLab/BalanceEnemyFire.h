// Hits of a group of enemies attacking one player (BalanceLab R10): only holders of the group's attack tokens start attacks.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyTokenPool.h"

struct FBalanceEnemy;
struct FShotDamage;

struct FBalanceHit
{
	float Time = 0.f;
	const FShotDamage* Damage = nullptr;
};

/** The enemies all see the player and are in the player's view. */
class TYPICALSHOOTEREDITOR_API FBalanceEnemyFire
{
public:
	/** Enemies must outlive this object; an enemy's id is its index. */
	explicit FBalanceEnemyFire(TConstArrayView<FBalanceEnemy> Enemies, float StartTime = 0.f);

	/** The next hit before Until; unset = none. */
	TOptional<FBalanceHit> Step(float Until);

	void Kill(int32 Id, float Time);
	/** A kamikaze also dies by itself. */
	bool IsAlive(const int32 Id) const { return Members[Id].bAlive; }

private:
	struct FMember
	{
		bool bAlive = true;
		bool bHasToken = false;
		/** Earliest start of its next attack. */
		float ReadyTime = 0.f;
	};

	struct FPendingHit
	{
		FBalanceHit Hit;
		int32 Member = INDEX_NONE;
		/** The member's death from this time on does not stop it. */
		float CommitTime = 0.f;
	};

	void UpdateTokens(float Time);
	void StartAttack(int32 Id);
	/** Index of the soonest pending hit / of the token holder ready first, INDEX_NONE if none. */
	int32 FindNextHit() const;
	int32 FindNextAttacker() const;

	TConstArrayView<FBalanceEnemy> Enemies;
	TArray<FMember> Members;
	TArray<FPendingHit> PendingHits;
	FEnemyTokenPool Tokens;
	float NextUpdate;
};

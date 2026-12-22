// One fight of the balance lab's encounter, played event by event (BalanceLab R0b, R0b1). Magazine, cooldowns and a raised
// shield carry over between the waves.

#pragma once

#include "BalanceLab/BalanceDefence.h"
#include "BalanceLab/BalanceEnemyFire.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "CoreMinimal.h"

struct FBalanceEncounterParams;
struct FBalanceEnemy;
struct FBalanceSetupStats;

class FBalanceFight
{
public:
	/** Everything passed in must outlive the fight. */
	FBalanceFight(const FBalanceSetupStats& Setup, const FBalanceEncounterParams& Params, FRandomStream& Random);

	/** Fights Wave from now on; false = not over by MaxTime. Wave must live until the next one. */
	bool FightWave(const TArray<FBalanceEnemy>& Wave);
	/** The pause after a wave: only what still burns hits. */
	void Rest(float Delay);

	float GetTime() const { return Time; }
	/** Health lost so far. */
	float GetDamage() const { return DamageTaken; }

private:
	void TakeHit(const FBalanceHit& Hit);
	float GetNextActionTime() const;
	/** Does one thing the player has due now. */
	void Act();
	void Shoot();
	void ThrowSeries();
	void Explode();
	void HurtEnemy(int32 Id, float Amount);
	/** First living enemy from Id on, INDEX_NONE if none. */
	int32 FindAlive(int32 Id = 0) const;
	float RollCrit() const;

	const FBalanceSetupStats& Setup;
	const FBalanceEncounterParams& Params;
	FRandomStream& Random;
	FBalanceDefence Defence;
	TOptional<FBalanceWeaponClock> Weapon;
	/** Of one explosion, without a crit. */
	float GrenadeDamage = 0.f;
	float GrenadeReady = UE_BIG_NUMBER;
	/** Of the thrown grenades, soonest first. */
	TArray<float> ExplosionTimes;

	TConstArrayView<FBalanceEnemy> Enemies;
	TOptional<FBalanceEnemyFire> Fire;
	TArray<float> Health;

	float Time = 0.f;
	float DamageTaken = 0.f;
};

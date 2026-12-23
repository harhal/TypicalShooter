// A hypothetical fight of a setup against waves of enemies (BalanceLab R0a-R0b1): the player kills them one by one, the
// living attack by their tokens; the grenade and the shield are used as soon as they are ready.

#pragma once

#include "BalanceLab/BalanceLabSettings.h"
#include "CoreMinimal.h"
#include "Enemies/EnemyWaveSpawner.h"

struct FBalanceEnemy;
struct FBalanceSetupStats;

struct FBalanceEncounter
{
	/** As the game's arenas have them (LevelArenaWaves::Roll). */
	TArray<FEnemyWave> Waves;
	int32 Level = 1;
	/** From the death of a wave to the next one, seconds. */
	float WaveDelay = UBalanceLabSettings::Get().WaveDelay;
};

/** Unless told otherwise, the first fight of the window (UBalanceLabSettings). */
struct FBalanceEncounterParams
{
	float PlayerHealth = UBalanceLabSettings::Get().PlayerHealth;
	/** Chance of every projectile of the player to hit, 0-1, and share of the hits that land in the head. */
	float PlayerAccuracy = UBalanceLabSettings::Get().PlayerAccuracy;
	float HeadShare = UBalanceLabSettings::Get().HeadShare;
	/** Share of the enemies' hits that reach the player, 0-1. */
	float EnemyAccuracy = UBalanceLabSettings::Get().EnemyAccuracy;
	/** Enemies one grenade catches at full damage. */
	int32 GrenadeTargets = UBalanceLabSettings::Get().GrenadeTargets;
	bool bUseGrenade = true;
	bool bUseShield = true;
	/** A longer fight is given up, seconds. */
	float MaxTime = UBalanceLabSettings::Get().MaxFightTime;
};

/** Over many fights with rolled hits from a fixed seed. */
struct FBalanceEncounterResult
{
	/** Health lost in the whole fight, after the shield and armor; it goes on past the player's health. */
	float Damage = 0.f;
	/** The unluckiest fights (TailShare of UBalanceLabSettings) cost this much or more. */
	float DamageWorstTail = 0.f;
	/** Part of Damage taken by the setup's own pain converters. */
	float HealthPaid = 0.f;
	float ClearTime = 0.f;
	/** Share of fights in which the player outlives every wave, 0-1. */
	float WinShare = 0.f;
	/** Share of fights with every wave killed before MaxTime, 0-1. */
	float ClearedShare = 0.f;
};

namespace BalanceEncounters
{
	/** The enemies of the encounter at its level, wave by wave. Reads assets: game thread only. */
	TYPICALSHOOTEREDITOR_API TArray<TArray<FBalanceEnemy>> ResolveWaves(const FBalanceEncounter& Encounter);

	TYPICALSHOOTEREDITOR_API FBalanceEncounterResult Run(const FBalanceEncounter& Encounter, const FBalanceSetupStats& Setup,
		const FBalanceEncounterParams& Params);

	/** The same with resolved enemies, wave by wave; may run on any thread. */
	TYPICALSHOOTEREDITOR_API FBalanceEncounterResult Run(TConstArrayView<TArray<FBalanceEnemy>> Waves, float WaveDelay,
		const FBalanceSetupStats& Setup, const FBalanceEncounterParams& Params);
}

// When a weapon fires if its trigger is kept pressed (BalanceLab R6): bursts, the pause between them, jams.

#pragma once

#include "CoreMinimal.h"

struct FBalanceWeapon;

/** Starts cold at time 0. The player shoots again as soon as a jam is over. */
class TYPICALSHOOTEREDITOR_API FBalanceWeaponClock
{
public:
	explicit FBalanceWeaponClock(const FBalanceWeapon& Weapon);

	/** Time of the next shot, seconds; fires it. */
	float Fire();

	float GetNextShotTime() const { return NextShotTime; }
	/** Nothing to shoot at before Time; a jam goes on meanwhile. */
	void WaitUntil(const float Time) { NextShotTime = FMath::Max(NextShotTime, Time); }

private:
	void Jam(float Time);

	int32 ShotsPerBurst;
	float ShotInterval;
	float BurstInterval;
	int32 ShotsToJam;
	float JamTime;

	float NextShotTime = 0.f;
	int32 ShotsLeftInBurst;
	int32 ShotsSinceJam = 0;
};

// When a weapon fires if its trigger is kept pressed (BalanceLab R6): bursts, the pause between them, reloads.

#pragma once

#include "CoreMinimal.h"

struct FBalanceWeapon;

/** Starts with a full magazine at time 0. The player presses the trigger again right after a reload: in the game a held
 *  one does not resume the fire. */
class TYPICALSHOOTEREDITOR_API FBalanceWeaponClock
{
public:
	explicit FBalanceWeaponClock(const FBalanceWeapon& Weapon);

	/** Time of the next shot, seconds; fires it. */
	float Fire();

	float GetNextShotTime() const { return NextShotTime; }
	/** The last shot emptied the magazine; Fire has already started the reload. */
	bool HasJustEmptied() const { return bJustEmptied; }
	/** Reloads from Time on (a reload that could not start with the last shot). */
	void Reload(float Time);
	/** Nothing to shoot at before Time; a reload goes on meanwhile. */
	void WaitUntil(const float Time) { NextShotTime = FMath::Max(NextShotTime, Time); }

private:
	int32 ShotsPerBurst;
	float ShotInterval;
	float BurstInterval;
	int32 MagazineSize;
	float ReloadTime;

	float NextShotTime = 0.f;
	int32 ShotsLeftInBurst;
	int32 Rounds;
	bool bJustEmptied = false;
};

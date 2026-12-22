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
	/** Shots of a started burst are left: they go out even with the trigger released. */
	bool IsMidBurst() const { return ShotsLeftInBurst < ShotsPerBurst; }
	/** The trigger is pressed at Time after a break: the next shot is not earlier. */
	void Press(const float Time) { NextShotTime = FMath::Max(NextShotTime, Time); }

private:
	int32 ShotsPerBurst;
	float ShotInterval;
	float BurstInterval;
	int32 MagazineSize;
	float ReloadTime;

	float NextShotTime = 0.f;
	int32 ShotsLeftInBurst;
	int32 Rounds;
};

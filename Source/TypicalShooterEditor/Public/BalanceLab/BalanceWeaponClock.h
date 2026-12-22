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

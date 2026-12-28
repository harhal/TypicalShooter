// When the shots of a held trigger are due: bursts of shots with an interval between shots and between bursts. Pure time, no
// world: the fire rate does not depend on the frame rate.

#pragma once

#include "CoreMinimal.h"

struct TYPICALSHOOTER_API FBurstSchedule
{
	/** The trigger is pulled at Now: the first shot is due at once. */
	void Begin(double Now) { NextShotTime = Now; }
	void StartBurst(int32 Shots) { ShotsLeft = Shots; }
	void Stop() { ShotsLeft = 0; }
	/** Nothing left to fire: the time FireDue answered leads to the next burst. */
	bool IsBurstOver() const { return ShotsLeft <= 0; }

	/** Fires every shot of the burst due by Now. Returns the seconds until the next shot or, after the last one, the next burst
	 *  (never negative); unset if FireShot answered false, which ends the attack. */
	TOptional<float> FireDue(double Now, float DeltaSeconds, float ShotInterval, float BurstInterval, TFunctionRef<bool()> FireShot);

private:
	int32 ShotsLeft = 0;
	double NextShotTime = 0.0;
};

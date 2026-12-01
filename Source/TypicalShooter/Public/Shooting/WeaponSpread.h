// Spread of a weapon (receiver abilities R12): grows by a step per shot up to a maximum and recovers linearly over time.
// Kept by the server-side attack ability; the shot direction deviates randomly within the current spread.

#pragma once

#include "CoreMinimal.h"

struct TYPICALSHOOTER_API FWeaponSpread
{
	/** Spread at time Now (seconds), degrees: the last value minus the recovery since the last shot, never negative. */
	float Get(double Now, float RecoveryPerSecond) const;

	/** A shot at Now: the recovered spread grows by PerShot, capped at Max. */
	void AddShot(double Now, float RecoveryPerSecond, float PerShot, float Max);

	/** Direction deviated randomly from Direction by up to Degrees (uniform within the cone). */
	static FVector Deviate(const FVector& Direction, float Degrees);

private:
	float Degrees = 0.f;
	double Time = 0.0;
};

// How much of a push is accepted (push and stun R1, R2, R4): resistance, then the limit, which the pushes still going occupy
// with their current speed. Pure logic without a world.

#pragma once

#include "CoreMinimal.h"

struct FPushableSettings;
struct FPushRules;

/** What became of one push. */
struct FPushAnswer
{
	/** Speed the push gives at its start, cm/s. */
	float Accepted = 0.f;
	/** Stun made of what went over the limit. */
	float ToStun = 0.f;
};

struct TYPICALSHOOTER_API FPushMeter
{
	/** A push of Strength cm/s comes at Now. */
	FPushAnswer Add(float Strength, double Now, const FPushableSettings& Settings, const FPushRules& Rules);

	/** Sum of the pushes still going at Now, cm/s. */
	float GetSpeed(double Now) const;

private:
	struct FPush
	{
		float Speed = 0.f;
		double Start = 0.0;
		float Duration = 0.f;
	};

	TArray<FPush> Pushes;
};

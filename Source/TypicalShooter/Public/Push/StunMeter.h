// The stun built up by an enemy (push and stun R7, R9): resistance, an even fade, the threshold that stuns, and the guard
// after a stun. Pure logic without a world.

#pragma once

#include "CoreMinimal.h"

struct FHudStun;
struct FPushableSettings;
struct FPushRules;

struct TYPICALSHOOTER_API FStunMeter
{
	/** Stun comes at Now; true when this stuns. */
	bool Add(float Stun, double Now, const FPushableSettings& Settings, const FPushRules& Rules);

	/** Stunned from Now on, whatever has built up, the resistance and the guard. */
	void Start(double Now, const FPushableSettings& Settings, const FPushRules& Rules);

	/** What is left at Now of the stun built up. */
	float GetBuildup(double Now) const;

	bool IsStunned(const double Now) const { return Now < StunEnd; }

	/** The stun is over, but nothing builds up yet. */
	bool IsGuarded(const double Now) const { return !IsStunned(Now) && Now < GuardEnd; }

	/** For the HUD; the last touch and the last resisted push are not its business. */
	void Tell(FHudStun& Hud, const FPushableSettings& Settings) const;

private:
	/** Built up at Time, loses FadeSpeed per second since. */
	float Buildup = 0.f;
	float FadeSpeed = 0.f;
	double Time = 0.0;
	double StunStart = -UE_BIG_NUMBER;
	double StunEnd = -UE_BIG_NUMBER;
	double GuardEnd = -UE_BIG_NUMBER;
};

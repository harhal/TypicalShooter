// The bars over one enemy by time (push and stun R19-R20a): told what has changed and when, knows what to show at any moment since.
// Pure logic without a world; times are of the server's clock.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Stun_Model.h"

struct FEnemyBarsLook;
struct FHudHealth;

struct TYPICALSHOOTER_API FEnemyBars
{
	/** Less than before is a hit; the first health known is not. */
	void SetHealth(const FHudHealth& Health, double Now, const FEnemyBarsLook& Look);

	void SetStun(const FHudStun& InStun) { Stun = InStun; }

	/** Untouched, dead or long since hit: 0; otherwise 1, less while they fade out. Never while it is stunned or guarded. */
	float GetOpacity(double Now, const FEnemyBarsLook& Look) const;

	float GetHealth() const { return HealthShare; }
	const FHudStun& GetStun() const { return Stun; }

	/** The end of the trail of what was lost; the health itself when it has caught up. */
	float GetTrail(double Now, const FEnemyBarsLook& Look) const;

private:
	float HealthShare = 0.f;
	float MaxHealth = 0.f;
	/** The trail at TrailTime, when the health last fell. */
	float TrailShare = 0.f;
	double TrailTime = -UE_BIG_NUMBER;
	double HurtTime = -UE_BIG_NUMBER;
	FHudStun Stun;
};

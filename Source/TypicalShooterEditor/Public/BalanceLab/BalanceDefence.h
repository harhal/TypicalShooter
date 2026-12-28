// What of a hit reaches the player's health (BalanceLab R11): the shields first, then armor. The raised shield of a
// receiver goes up as soon as it is ready, the one in the shield slot works by itself.

#pragma once

#include "BalanceLab/BalanceItemShield.h"
#include "CoreMinimal.h"
#include "Shield/ShieldTypes.h"

struct FBalanceSetupStats;

class TYPICALSHOOTEREDITOR_API FBalanceDefence
{
public:
	/** bPaidRaises: every raise after the first waits for Charge (power sources R11). */
	FBalanceDefence(const FBalanceSetupStats& Setup, bool bUseShield, bool bPaidRaises = false);

	/** Health lost to a hit at Time; times never go back. */
	float TakeHit(float Time, const FShotDamage& Damage);

	/** The player does not raise the shield between From and Until (no enemies); its cooldown goes on. */
	void Rest(float From, float Until);

	/** Raises and lowers the shield up to Time. */
	void Advance(float Time);

	/** Cooled down by Time and not paid for. */
	bool NeedsCharge(float Time) const;
	void Charge(float Time);
	/** UE_BIG_NUMBER without a shield or while it waits for Charge. */
	float GetNextChangeTime(float Time) const;

private:
	void Lower(float Time);

	float DamageShare;
	TOptional<FShieldSnapshot> Shield;
	TOptional<FBalanceItemShield> ItemShield;
	bool bPaidRaises;
	bool bCharged = true;
	bool bUp = false;
	float Capacity = 0.f;
	/** When a raised shield runs out / a lowered one is ready. */
	float NextChange = 0.f;
	/** Not raised before this time. */
	float RestUntil = 0.f;
};

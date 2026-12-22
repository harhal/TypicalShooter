// What of a hit reaches the player's health (BalanceLab R11): the shield first, then armor. The shield is raised as soon as
// it is ready.

#pragma once

#include "CoreMinimal.h"
#include "Shield/ShieldTypes.h"

class TYPICALSHOOTEREDITOR_API FBalanceDefence
{
public:
	FBalanceDefence(float Armor, const TOptional<FShieldSnapshot>& Shield);

	/** Health lost to a hit at Time; times never go back. */
	float TakeHit(float Time, const FShotDamage& Damage);

	/** The player does not raise the shield between From and Until (no enemies); its cooldown goes on. */
	void Rest(float From, float Until);

private:
	/** Raises and lowers the shield up to Time. */
	void Advance(float Time);
	void Lower(float Time);

	float DamageShare;
	TOptional<FShieldSnapshot> Shield;
	bool bUp = false;
	float Capacity = 0.f;
	/** When a raised shield runs out / a lowered one is ready. */
	float NextChange = 0.f;
	/** Not raised before this time. */
	float RestUntil = 0.f;
};

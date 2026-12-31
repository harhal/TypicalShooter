// What of a hit reaches the player's health (BalanceLab R11): the shield in the shield slot first, then armor.

#pragma once

#include "BalanceLab/BalanceItemShield.h"
#include "CoreMinimal.h"

struct FBalanceSetupStats;

class TYPICALSHOOTEREDITOR_API FBalanceDefence
{
public:
	FBalanceDefence(const FBalanceSetupStats& Setup, bool bUseShield);

	/** Health lost to a hit at Time; times never go back. */
	float TakeHit(float Time, const FShotDamage& Damage);

private:
	float DamageShare;
	TOptional<FBalanceItemShield> Shield;
};

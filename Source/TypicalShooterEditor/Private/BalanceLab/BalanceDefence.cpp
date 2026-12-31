#include "BalanceLab/BalanceDefence.h"

#include "BalanceLab/BalanceSetup.h"
#include "Stats/CharacterStats.h"

FBalanceDefence::FBalanceDefence(const FBalanceSetupStats& Setup, const bool bUseShield)
	: DamageShare(1.f - CharacterStats::ArmorReduction(Setup.Armor))
	, Shield(bUseShield ? Setup.Shield : TOptional<FBalanceItemShield>())
{
}

float FBalanceDefence::TakeHit(const float Time, const FShotDamage& Damage)
{
	FShotDamage Passed = Damage;
	if (Shield.IsSet())
	{
		Shield->Absorb(Time, Passed);
	}
	return Passed.GetTotal() * DamageShare;
}

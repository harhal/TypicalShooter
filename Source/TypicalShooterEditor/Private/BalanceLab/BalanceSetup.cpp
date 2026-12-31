#include "BalanceLab/BalanceSetup.h"

#include "BalanceLab/BalanceItemWeapon.h"
#include "Shooting/AttackAttributeSet.h"

FAttackStats BalanceSetup::ResolveAttack(const TConstArrayView<FAttackStatBonus> BaseStats)
{
	return UAttackAttributeSet::ResolveStats([BaseStats](const EAttackAttribute Attribute)
	{
		// The last value of an attribute wins, as in the game.
		const int32 Index = BaseStats.FindLastByPredicate([Attribute](const FAttackStatBonus& Stat) { return Stat.Attribute == Attribute; });
		return Index != INDEX_NONE ? BaseStats[Index].Value : UAttackAttributeSet::GetDefaultValue(Attribute);
	});
}

FBalanceSetupStats BalanceSetup::Resolve(const TConstArrayView<FBalanceSetupItem> Items)
{
	FBalanceSetupStats Stats;
	Stats.Weapon = BalanceItemWeapon::Find(Items);
	BalanceItemShield::AddTo(Stats, Items);
	return Stats;
}

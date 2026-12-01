#include "Shooting/WeaponStats.h"

#include "Shooting/AttackAttributeSet.h"
#include "Stats/CharacterStats.h"

namespace WeaponStats
{
	void Apply(FAttackStats& Stats, const UAbilitySystemComponent& Asc)
	{
		Stats.Damage.Scale(CharacterStats::Scale(1.f, CharacterStats::Get(Asc, ECharacterStat::WeaponDamage)));
		const float FireRate = CharacterStats::Get(Asc, ECharacterStat::FireRate);
		Stats.ShotInterval = CharacterStats::Divide(Stats.ShotInterval, FireRate);
		Stats.BurstInterval = CharacterStats::Divide(Stats.BurstInterval, FireRate);
	}

	FAttackStats Read(const UAbilitySystemComponent& Asc, const EAttackSlot Slot)
	{
		FAttackStats Stats = UAttackAttributeSet::ReadStats(Asc, Slot);
		Apply(Stats, Asc);
		return Stats;
	}
}

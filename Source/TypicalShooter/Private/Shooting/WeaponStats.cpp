#include "Shooting/WeaponStats.h"

#include "Shooting/AttackAttributeSet.h"
#include "Stats/CharacterStats.h"

namespace WeaponStats
{
	void Apply(FAttackStats& Stats, const FCharacterStatValues& Bonuses)
	{
		Stats.Damage.Scale(CharacterStats::Scale(1.f, Bonuses.Get(ECharacterStat::WeaponDamage)));
		const float FireRate = Bonuses.Get(ECharacterStat::FireRate);
		Stats.ShotInterval = CharacterStats::Divide(Stats.ShotInterval, FireRate);
		Stats.BurstInterval = CharacterStats::Divide(Stats.BurstInterval, FireRate);
		const float Accuracy = Bonuses.Get(ECharacterStat::Accuracy);
		Stats.RecoilPitch = CharacterStats::Divide(Stats.RecoilPitch, Accuracy);
		Stats.RecoilYaw = CharacterStats::Divide(Stats.RecoilYaw, Accuracy);
		Stats.SpreadPerShot = CharacterStats::Divide(Stats.SpreadPerShot, Accuracy);
	}

	void Apply(FAttackStats& Stats, const UAbilitySystemComponent& Asc)
	{
		Apply(Stats, CharacterStats::Read(Asc));
	}

	FAttackStats Read(const UAbilitySystemComponent& Asc, const EAttackSlot Slot)
	{
		FAttackStats Stats = UAttackAttributeSet::ReadStats(Asc, Slot);
		Apply(Stats, Asc);
		return Stats;
	}
}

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
		const float Accuracy = CharacterStats::Get(Asc, ECharacterStat::Accuracy);
		Stats.RecoilPitch = CharacterStats::Divide(Stats.RecoilPitch, Accuracy);
		Stats.RecoilYaw = CharacterStats::Divide(Stats.RecoilYaw, Accuracy);
		Stats.SpreadPerShot = CharacterStats::Divide(Stats.SpreadPerShot, Accuracy);
	}

	FAttackStats Read(const UAbilitySystemComponent& Asc, const EAttackSlot Slot)
	{
		FAttackStats Stats = UAttackAttributeSet::ReadStats(Asc, Slot);
		Apply(Stats, Asc);
		return Stats;
	}
}

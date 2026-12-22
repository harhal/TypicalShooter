#include "Grenade/GrenadeStats.h"

#include "Stats/CharacterStats.h"

namespace GrenadeStats
{
	FGrenadeSnapshot MakeSnapshot(const FGrenadeParams& Params, const FCharacterStatValues& Bonuses, const float CritRandom01)
	{
		using namespace CharacterStats;
		FGrenadeSnapshot Snapshot;
		Snapshot.Damage = Params.Damage;
		Snapshot.Damage.Scale(Scale(1.f, Bonuses.Get(ECharacterStat::GrenadeDamage))
			* RollCritMultiplier(Bonuses.Get(ECharacterStat::CritChance), Bonuses.Get(ECharacterStat::CritDamage), CritRandom01));
		Snapshot.Radius = Scale(Params.Radius, Bonuses.Get(ECharacterStat::GrenadeRadius));
		Snapshot.FuseTime = Params.FuseTime;
		Snapshot.Explosion = Params.Explosion;
		return Snapshot;
	}

	FGrenadeSnapshot MakeSnapshot(const FGrenadeParams& Params, const UAbilitySystemComponent& Thrower, const float CritRandom01)
	{
		return MakeSnapshot(Params, CharacterStats::Read(Thrower), CritRandom01);
	}
}

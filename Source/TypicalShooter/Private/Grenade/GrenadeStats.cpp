#include "Grenade/GrenadeStats.h"

#include "Stats/CharacterStats.h"

namespace GrenadeStats
{
	FGrenadeSnapshot MakeSnapshot(const FGrenadeParams& Params, const UAbilitySystemComponent& Thrower, const float CritRandom01)
	{
		using namespace CharacterStats;
		FGrenadeSnapshot Snapshot;
		Snapshot.Damage = Params.Damage;
		Snapshot.Damage.Scale(Scale(1.f, Get(Thrower, ECharacterStat::GrenadeDamage))
			* RollCritMultiplier(Get(Thrower, ECharacterStat::CritChance), Get(Thrower, ECharacterStat::CritDamage), CritRandom01));
		Snapshot.Radius = Scale(Params.Radius, Get(Thrower, ECharacterStat::GrenadeRadius));
		Snapshot.FuseTime = Params.FuseTime;
		Snapshot.Explosion = Params.Explosion;
		return Snapshot;
	}
}

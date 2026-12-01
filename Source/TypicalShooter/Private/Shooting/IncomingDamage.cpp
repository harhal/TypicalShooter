#include "Shooting/IncomingDamage.h"

#include "Stats/CharacterStats.h"

namespace IncomingDamage
{
	FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target)
	{
		FShotDamage Result = Damage;
		Result.Scale(1.f - CharacterStats::ArmorReduction(CharacterStats::Get(Target, ECharacterStat::Armor)));
		return Result;
	}
}

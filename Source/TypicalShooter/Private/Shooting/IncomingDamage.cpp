#include "Shooting/IncomingDamage.h"

#include "AbilitySystemComponent.h"
#include "Shield/ItemShieldAbility.h"
#include "Stats/CharacterStats.h"

namespace IncomingDamage
{
	FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target)
	{
		// The shield first, then armor on what passes.
		UItemShieldAbility* Shield = UItemShieldAbility::FindOn(Target);
		FShotDamage Result = Shield ? Shield->Absorb(Damage) : Damage;
		Result.Scale(1.f - CharacterStats::ArmorReduction(CharacterStats::Get(Target, ECharacterStat::Armor)));
		return Result;
	}
}

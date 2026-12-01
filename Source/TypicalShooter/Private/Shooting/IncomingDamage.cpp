#include "Shooting/IncomingDamage.h"

#include "AbilitySystemComponent.h"
#include "Shield/ShieldComponent.h"
#include "Stats/CharacterStats.h"

namespace IncomingDamage
{
	FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target)
	{
		// The shield first, then armor on what passes (R9, R18).
		const AActor* Owner = Target.GetOwner();
		UShieldComponent* Shield = Owner ? Owner->FindComponentByClass<UShieldComponent>() : nullptr;
		FShotDamage Result = Shield ? Shield->Absorb(Damage) : Damage;
		Result.Scale(1.f - CharacterStats::ArmorReduction(CharacterStats::Get(Target, ECharacterStat::Armor)));
		return Result;
	}
}

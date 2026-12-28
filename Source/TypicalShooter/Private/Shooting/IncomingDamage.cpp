#include "Shooting/IncomingDamage.h"

#include "AbilitySystemComponent.h"
#include "Shield/ItemShieldComponent.h"
#include "Shield/ShieldComponent.h"
#include "Stats/CharacterStats.h"

namespace IncomingDamage
{
	FShotDamage Mitigate(const FShotDamage& Damage, const UAbilitySystemComponent& Target)
	{
		// The shields first, then armor on what passes (R9, R18).
		const AActor* Owner = Target.GetOwner();
		UShieldComponent* Shield = Owner ? Owner->FindComponentByClass<UShieldComponent>() : nullptr;
		UItemShieldComponent* ItemShield = Owner ? Owner->FindComponentByClass<UItemShieldComponent>() : nullptr;
		FShotDamage Result = Shield ? Shield->Absorb(Damage) : Damage;
		Result = ItemShield ? ItemShield->Absorb(Result) : Result;
		Result.Scale(1.f - CharacterStats::ArmorReduction(CharacterStats::Get(Target, ECharacterStat::Armor)));
		return Result;
	}
}

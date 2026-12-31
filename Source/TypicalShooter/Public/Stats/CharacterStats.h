// Formulas of crits and armor, and the armor of an ability system component. Their numbers: Project Settings -> Game ->
// Character Stats (UCharacterStatSettings).

#pragma once

#include "CoreMinimal.h"

class UAbilitySystemComponent;

namespace CharacterStats
{
	/** Current armor of Asc; 0 if it has no stats set (enemies). */
	TYPICALSHOOTER_API float GetArmor(const UAbilitySystemComponent& Asc);

	/** Crit probability 0..1 from percentage points. */
	TYPICALSHOOTER_API float CritChance(float ChancePercent);
	/** Damage multiplier of a crit: BaseCritMultiplier + CritDamagePercent / 100. */
	TYPICALSHOOTER_API float CritMultiplier(float CritDamagePercent);
	/** Damage multiplier of one crit roll: CritMultiplier if Random01 (uniform 0..1) < CritChance, else 1 (R10). */
	TYPICALSHOOTER_API float RollCritMultiplier(float ChancePercent, float CritDamagePercent, float Random01);
	/** Share of incoming damage armor removes: Armor / (Armor + HalfDamageArmor), 0 for no or negative armor. */
	TYPICALSHOOTER_API float ArmorReduction(float Armor);
}

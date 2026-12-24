// Formulas that combine a receiver's base value with a character stat (receiver abilities R7, R9, R10), and reading a
// stat from an ability system component. Their numbers: Project Settings -> Game -> Character Stats (UCharacterStatSettings).

#pragma once

#include "CoreMinimal.h"
#include "Stats/CharacterStatsAttributeSet.h"

class UAbilitySystemComponent;

/** Values of every character stat, detached from an ability system component: what the formulas need. All 0 by default. */
struct TYPICALSHOOTER_API FCharacterStatValues
{
	FCharacterStatValues() { Values.Init(0.f, static_cast<int32>(ECharacterStat::Count)); }

	float Get(const ECharacterStat Stat) const { return Values[static_cast<int32>(Stat)]; }
	void Add(const ECharacterStat Stat, const float Value) { Values[static_cast<int32>(Stat)] += Value; }

private:
	TArray<float> Values;
};

namespace CharacterStats
{
	/** Current values of all stats of Asc. */
	TYPICALSHOOTER_API FCharacterStatValues Read(const UAbilitySystemComponent& Asc);

	/** Current value of Stat; 0 if Asc has no stats set (enemies have no bonuses, R24). */
	TYPICALSHOOTER_API float Get(const UAbilitySystemComponent& Asc, ECharacterStat Stat);

	/** Base x (1 + BonusPercent / 100), never negative ("x" stats: damage, radius, shield strength / duration). */
	TYPICALSHOOTER_API float Scale(float Base, float BonusPercent);
	/** Base / (1 + BonusPercent / 100) ("divide" stats: fire rate on intervals, accuracy on recoil). */
	TYPICALSHOOTER_API float Divide(float Base, float BonusPercent);
	/** Base x (1 - BonusPercent / 100), never below MinCooldownShare of the base. */
	TYPICALSHOOTER_API float Cooldown(float Base, float BonusPercent);

	/** Crit probability 0..1 from percentage points. */
	TYPICALSHOOTER_API float CritChance(float ChancePercent);
	/** Damage multiplier of a crit: BaseCritMultiplier + CritDamagePercent / 100. */
	TYPICALSHOOTER_API float CritMultiplier(float CritDamagePercent);
	/** Damage multiplier of one crit roll: CritMultiplier if Random01 (uniform 0..1) < CritChance, else 1 (R10). */
	TYPICALSHOOTER_API float RollCritMultiplier(float ChancePercent, float CritDamagePercent, float Random01);
	/** Share of incoming damage armor removes: Armor / (Armor + HalfDamageArmor), 0 for no or negative armor. */
	TYPICALSHOOTER_API float ArmorReduction(float Armor);
}

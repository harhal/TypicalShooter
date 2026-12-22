#include "Stats/CharacterStats.h"

#include "AbilitySystemComponent.h"

namespace CharacterStats
{
	namespace Private
	{
		constexpr float MinCooldownShare = 0.2f;
		constexpr float BaseCritMultiplier = 1.5f;
		/** Smallest divisor of Divide: a bonus of -90 % or worse slows ten times at most. */
		constexpr float MinDivisor = 0.1f;
	}

	float Get(const UAbilitySystemComponent& Asc, const ECharacterStat Stat)
	{
		const FGameplayAttribute Attribute = UCharacterStatsAttributeSet::GetAttribute(Stat);
		return Attribute.IsValid() && Asc.HasAttributeSetForAttribute(Attribute) ? Asc.GetNumericAttribute(Attribute) : 0.f;
	}

	FCharacterStatValues Read(const UAbilitySystemComponent& Asc)
	{
		FCharacterStatValues Values;
		for (int32 Index = 0; Index < static_cast<int32>(ECharacterStat::Count); ++Index)
		{
			const ECharacterStat Stat = static_cast<ECharacterStat>(Index);
			Values.Add(Stat, Get(Asc, Stat));
		}
		return Values;
	}

	float Scale(const float Base, const float BonusPercent)
	{
		return Base * FMath::Max(1.f + BonusPercent / 100.f, 0.f);
	}

	float Divide(const float Base, const float BonusPercent)
	{
		return Base / FMath::Max(1.f + BonusPercent / 100.f, Private::MinDivisor);
	}

	float Cooldown(const float Base, const float BonusPercent)
	{
		return FMath::Max(Base * (1.f - BonusPercent / 100.f), Base * Private::MinCooldownShare);
	}

	float CritChance(const float ChancePercent)
	{
		return FMath::Clamp(ChancePercent / 100.f, 0.f, 1.f);
	}

	float CritMultiplier(const float CritDamagePercent)
	{
		return Private::BaseCritMultiplier + CritDamagePercent / 100.f;
	}

	float ArmorReduction(const float Armor)
	{
		return Armor > 0.f ? Armor / (Armor + 100.f) : 0.f;
	}
}

float CharacterStats::RollCritMultiplier(const float ChancePercent, const float CritDamagePercent, const float Random01)
{
	return Random01 < CritChance(ChancePercent) ? CritMultiplier(CritDamagePercent) : 1.f;
}

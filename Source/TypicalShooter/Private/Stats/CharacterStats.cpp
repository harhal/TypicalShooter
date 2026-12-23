#include "Stats/CharacterStats.h"

#include "AbilitySystemComponent.h"
#include "Math/UnitConversion.h"
#include "Stats/CharacterStatSettings.h"

namespace CharacterStats
{
	namespace Private
	{
		const UCharacterStatSettings& Settings() { return *GetDefault<UCharacterStatSettings>(); }

		/** 25 % -> 0.25. */
		float ToShare(const float Percent) { return FUnitConversion::Convert(Percent, EUnit::Percentage, EUnit::Multiplier); }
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
		return Base * FMath::Max(1.f + Private::ToShare(BonusPercent), 0.f);
	}

	float Divide(const float Base, const float BonusPercent)
	{
		return Base / FMath::Max(1.f + Private::ToShare(BonusPercent), Private::Settings().MinDivisor);
	}

	float Cooldown(const float Base, const float BonusPercent)
	{
		return Base * FMath::Max(1.f - Private::ToShare(BonusPercent), Private::Settings().MinCooldownShare);
	}

	float CritChance(const float ChancePercent)
	{
		return FMath::Clamp(Private::ToShare(ChancePercent), 0.f, 1.f);
	}

	float CritMultiplier(const float CritDamagePercent)
	{
		return Private::Settings().BaseCritMultiplier + Private::ToShare(CritDamagePercent);
	}

	float ArmorReduction(const float Armor)
	{
		return Armor > 0.f ? Armor / (Armor + Private::Settings().HalfDamageArmor) : 0.f;
	}
}

float CharacterStats::RollCritMultiplier(const float ChancePercent, const float CritDamagePercent, const float Random01)
{
	return Random01 < CritChance(ChancePercent) ? CritMultiplier(CritDamagePercent) : 1.f;
}

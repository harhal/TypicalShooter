#include "Stats/CharacterStats.h"

#include "AbilitySystemComponent.h"
#include "Math/UnitConversion.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Stats/CharacterStatSettings.h"

namespace CharacterStats
{
	namespace Private
	{
		const UCharacterStatSettings& Settings() { return *GetDefault<UCharacterStatSettings>(); }

		/** 25 % -> 0.25. */
		float ToShare(const float Percent) { return FUnitConversion::Convert(Percent, EUnit::Percentage, EUnit::Multiplier); }
	}

	float GetArmor(const UAbilitySystemComponent& Asc)
	{
		const FGameplayAttribute Attribute = UCharacterStatsAttributeSet::GetArmorAttribute();
		return Asc.HasAttributeSetForAttribute(Attribute) ? Asc.GetNumericAttribute(Attribute) : 0.f;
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

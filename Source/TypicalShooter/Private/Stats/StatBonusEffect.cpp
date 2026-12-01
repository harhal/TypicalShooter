#include "Stats/StatBonusEffect.h"

UStatBonusEffect::UStatBonusEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	for (int32 Index = 0; Index < static_cast<int32>(ECharacterStat::Count); ++Index)
	{
		const ECharacterStat Stat = static_cast<ECharacterStat>(Index);
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataName = GetMagnitudeName(Stat);

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UCharacterStatsAttributeSet::GetAttribute(Stat);
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		Modifiers.Add(Modifier);
	}
}

FName UStatBonusEffect::GetMagnitudeName(const ECharacterStat Stat)
{
	return FName(*FString::Printf(TEXT("StatBonus.%d"), static_cast<int32>(Stat)));
}

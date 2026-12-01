#include "Loot/LootModifier.h"

FPowerThresholdEffect ULootModifier::Roll(FRandomStream& Stream, const float LevelMultiplier) const
{
	FPowerThresholdEffect Step;
	Step.Threshold = Threshold.Roll(Stream, LevelMultiplier);
	Step.CharacterEffect = CharacterEffect;
	for (const FLootStatRange& Bonus : StatBonuses)
	{
		Step.StatBonuses.Add(Bonus.Roll(Stream, LevelMultiplier));
	}
	return Step;
}

#include "Loot/LootModifier.h"

#include "Content/ProblemText.h"
#include "Misc/DataValidation.h"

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

#if WITH_EDITOR
EDataValidationResult ULootModifier::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	if (Addition.IsEmpty() && StatBonuses.IsEmpty() && !CharacterEffect)
	{
		Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("The modifier adds nothing"))));
	}
	if (DescriptionLine.IsEmpty())
	{
		Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("The modifier has no description line"))));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context),
		Context.GetNumErrors() > ErrorsBefore ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

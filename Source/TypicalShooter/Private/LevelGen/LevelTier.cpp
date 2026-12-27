#include "LevelGen/LevelTier.h"

#include "Content/ProblemText.h"
#include "Enemies/EnemyCharacter.h"
#include "Misc/DataValidation.h"

#if WITH_EDITOR
EDataValidationResult ULevelTier::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (!BossClass.IsNull())
	{
		return CombineDataValidationResults(Result, EDataValidationResult::Valid);
	}
	Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("The tier has no boss: its boss arenas have no fight."))));
	return EDataValidationResult::Invalid;
}
#endif

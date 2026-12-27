#include "Run/RunDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#include "Run/RunLevels.h"

EDataValidationResult URunDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FString> Problems = RunLevels::Validate(*this);
	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return Problems.IsEmpty() ? CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid) : EDataValidationResult::Invalid;
}
#endif

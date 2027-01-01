#include "OfficeWorkers/OfficeWorkerActivity.h"

#include "Content/ProblemText.h"
#include "Misc/DataValidation.h"

#if WITH_EDITOR
EDataValidationResult UOfficeWorkerActivity::IsDataValid(FDataValidationContext& Context) const
{
	if (!Clip)
	{
		Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("The activity has no clip"))));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Clip ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}
#endif

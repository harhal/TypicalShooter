#include "Recycling/RecyclingStationType.h"

#include "Misc/DataValidation.h"

#if WITH_EDITOR
EDataValidationResult URecyclingStationType::IsDataValid(FDataValidationContext& Context) const
{
	if (!BayShape.IsValid())
	{
		Context.AddError(INVTEXT("No robot fits into the station: Bay Shape."));
	}
	if (ProcessingTime <= 0.f || RunsUntilLocked <= 0)
	{
		Context.AddError(INVTEXT("The station needs Processing Time and Runs Until Locked."));
	}
	const bool bComplete = !Outputs.ContainsByPredicate([](const FRecyclingOutput& Output)
	{
		return !Output.Cargo.IsValid() || !Output.Item || Output.ItemsPerUnit <= 0.f;
	});
	if (Outputs.IsEmpty() || !bComplete)
	{
		Context.AddError(INVTEXT("The station makes nothing of some cargo: Outputs."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

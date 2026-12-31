#include "Blood/BloodRules.h"

#include "Blood/BloodPuddle.h"
#include "Misc/DataValidation.h"

#if WITH_EDITOR
EDataValidationResult UBloodRules::IsDataValid(FDataValidationContext& Context) const
{
	if (!Prices.IsComplete())
	{
		Context.AddError(INVTEXT("A portion of blood costs or heals nothing: Prices."));
	}
	else if (!Prices.IsAlwaysALoss())
	{
		Context.AddError(INVTEXT("Own blood pays off: Injection and Station must heal less than Wound, Bite and Donation take."));
	}
	if (!PuddleClass)
	{
		Context.AddError(INVTEXT("Blood is not seen on the floor: Puddle Class."));
	}
	if (SmallestSpill <= 0.f || MergeDistance <= 0.f || ScatterDistance <= 0.f || FloorReach <= 0.f || MaxPuddles <= 0)
	{
		Context.AddError(INVTEXT("Puddles need Smallest Spill, Merge Distance, Scatter Distance, Floor Reach, Max Puddles."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

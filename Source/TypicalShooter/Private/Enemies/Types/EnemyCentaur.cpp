#include "Enemies/Types/EnemyCentaur.h"

#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Misc/DataValidation.h"

AEnemyCentaur::AEnemyCentaur(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.DoNotCreateDefaultSubobject(TEXT("Head Weak Spot")))
{
	GetStagger()->Settings.bEnabled = false;
	bCanRetreat = false;
	CoverUse.Pressure = CoverUse.Flank = CoverUse.Cover = EEnemyCoverUse::Never;
}

#if WITH_EDITOR
EDataValidationResult AEnemyCentaur::IsDataValid(FDataValidationContext& Context) const
{
	if (GetStagger()->Settings.bEnabled)
	{
		Context.AddError(INVTEXT("Hits stagger the boss: Stagger -> Settings -> Enabled."));
	}
	if (bCanRetreat || CoverUse.Pressure != EEnemyCoverUse::Never || CoverUse.Flank != EEnemyCoverUse::Never || CoverUse.Cover != EEnemyCoverUse::Never)
	{
		Context.AddError(INVTEXT("The boss retreats or hides: Can Retreat, Cover Use."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

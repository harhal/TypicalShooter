#include "Enemies/Types/EnemyPlasmaPool.h"

#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "NeoPlasma/PlasmedEffect.h"

void AEnemyPlasmaPool::Spill(AActor* Source, const AActor* InSpared)
{
	Spared = InSpared;
	Arm(PoolRadius, 0.f, PoolTime, 0.f, Source);
}

bool AEnemyPlasmaPool::CanBurn(const AActor& Actor) const
{
	return Spared != &Actor && !Actor.IsA<ANeoPlasmaCore>();
}

void AEnemyPlasmaPool::BurnActor(AActor& Actor) const
{
	UPlasmedEffect::Give(Actor, Status, GetDamageInstigator());
}

#if WITH_EDITOR
EDataValidationResult AEnemyPlasmaPool::IsDataValid(FDataValidationContext& Context) const
{
	if (PoolRadius <= 0.f || PoolTime <= 0.f || !Status || DamageInterval <= 0.f || ReachHeight <= 0.f)
	{
		Context.AddError(INVTEXT("The pool burns nobody: Pool Radius, Pool Time, Status, Damage Interval, Reach Height."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

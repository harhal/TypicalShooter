#include "Enemies/Types/EnemyPlasmaPool.h"

#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"

void AEnemyPlasmaPool::Spill(const float DamageScale, AActor* Source, const AActor* InSpared)
{
	Spared = InSpared;
	Arm(PoolRadius, 0.f, PoolTime, DamagePerSecond * DamageScale, Source);
}

bool AEnemyPlasmaPool::CanBurn(const AActor& Actor) const
{
	return Spared != &Actor && !Actor.IsA<ANeoPlasmaCore>();
}

#if WITH_EDITOR
EDataValidationResult AEnemyPlasmaPool::IsDataValid(FDataValidationContext& Context) const
{
	if (PoolRadius <= 0.f || PoolTime <= 0.f || DamagePerSecond <= 0.f || DamageInterval <= 0.f || ReachHeight <= 0.f)
	{
		Context.AddError(INVTEXT("The pool burns nobody: Pool Radius, Pool Time, Damage Per Second, Damage Interval, Reach Height."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

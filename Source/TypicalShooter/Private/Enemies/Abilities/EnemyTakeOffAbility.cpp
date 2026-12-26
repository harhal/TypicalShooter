#include "Enemies/Abilities/EnemyTakeOffAbility.h"

#include "Enemies/Types/EnemyImpDrone.h"
#include "Misc/DataValidation.h"

void UEnemyTakeOffAbility::TakeOff()
{
	if (AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(GetEnemy()))
	{
		Drone->TakeOff(GetTarget());
	}
}

bool UEnemyTakeOffAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(&Enemy);
	if (!Drone || Drone->IsDead() || !InTarget || Drone->GetMode() != EImpDroneMode::Stealth)
	{
		return false;
	}
	return Drone->IsHurt() || FVector::Dist(Drone->GetActorLocation(), InTarget->GetActorLocation()) < Range;
}

#if WITH_EDITOR
EDataValidationResult UEnemyTakeOffAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f)
	{
		Context.AddError(INVTEXT("Only a hurt drone would take off: Range."));
	}
	if (bAttack)
	{
		Context.AddError(INVTEXT("The take-off is no attack: Attack must be off."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

#include "Enemies/Abilities/EnemyDrinkAbility.h"

#include "Blood/BloodPuddle.h"
#include "Blood/BloodTankComponent.h"
#include "Enemies/Types/EnemyLeech.h"
#include "Misc/DataValidation.h"

UEnemyDrinkAbility::UEnemyDrinkAbility()
{
	bAttack = false;
}

bool UEnemyDrinkAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyLeech* Leech = Cast<AEnemyLeech>(&Enemy);
	return Leech && !Leech->GetTank()->IsFull() && InTarget && InTarget->IsA<ABloodPuddle>() && Super::CanReach(Enemy, InTarget);
}

void UEnemyDrinkAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	const AEnemyLeech* Leech = Cast<AEnemyLeech>(&Enemy);
	ABloodPuddle* Puddle = Cast<ABloodPuddle>(GetTarget());
	if (!Leech || !Puddle) // somebody else drank it
	{
		Break();
		return;
	}
	Elapsed += DeltaSeconds;
	if (Elapsed >= DrinkTime)
	{
		Leech->GetTank()->Add(Puddle->Drink(Leech->GetTank()->GetRoom()));
		K2_EndAbility();
	}
}

#if WITH_EDITOR
EDataValidationResult UEnemyDrinkAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || DrinkTime <= 0.f)
	{
		Context.AddError(INVTEXT("Drinking needs Range and Drink Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

#include "Enemies/Abilities/EnemyShredAbility.h"

#include "Enemies/Types/EnemyLunger.h"
#include "Misc/DataValidation.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingTags.h"
#include "Scrap/ScrapPile.h"

UEnemyShredAbility::UEnemyShredAbility()
{
	bAttack = false;
}

bool UEnemyShredAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AScrapPile* Pile = Cast<AScrapPile>(InTarget);
	const UCargoComponent* Cargo = Enemy.FindComponentByClass<UCargoComponent>();
	return Pile && Pile->GetAmount() > 0.f && Cargo && !Cargo->IsFull() && !Enemy.IsDead()
		&& FVector::Dist2D(Enemy.GetActorLocation(), Pile->GetActorLocation()) <= Range;
}

void UEnemyShredAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Elapsed = 0.f;
	if (AEnemyLunger* Lunger = Cast<AEnemyLunger>(&Enemy))
	{
		Lunger->SetMeleeState(EEnemyMeleeState::Shred, ShredTime);
	}
}

void UEnemyShredAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	AScrapPile* Pile = Cast<AScrapPile>(GetTarget());
	if (!Pile)
	{
		Break(); // somebody else took it
		return;
	}
	Elapsed += DeltaSeconds;
	if (Elapsed >= ShredTime)
	{
		UCargoComponent& Cargo = *Enemy.FindComponentByClass<UCargoComponent>();
		Cargo.Add(RecyclingTags::Cargo_Scrap, Pile->Take(Cargo.GetRoom()));
		K2_EndAbility();
	}
}

void UEnemyShredAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (AEnemyLunger* Lunger = Cast<AEnemyLunger>(&Enemy))
	{
		Lunger->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyShredAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || ShredTime <= 0.f)
	{
		Context.AddError(INVTEXT("Grinding a pile needs Range and Shred Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

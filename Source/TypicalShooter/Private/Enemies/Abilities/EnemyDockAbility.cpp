#include "Enemies/Abilities/EnemyDockAbility.h"

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyInvulnerableEffect.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/CargoReceiver.h"
#include "Recycling/ServiceRobotComponent.h"

UEnemyDockAbility::UEnemyDockAbility()
{
	bAttack = false;
}

bool UEnemyDockAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const ICargoReceiver* Receiver = Cast<ICargoReceiver>(InTarget);
	const UServiceRobotComponent* Service = Enemy.FindComponentByClass<UServiceRobotComponent>();
	const UCargoComponent* Cargo = Enemy.FindComponentByClass<UCargoComponent>();
	return Receiver && Service && Cargo && Service->HasClaimed(InTarget) && Receiver->IsFree() && Receiver->Accepts(*Cargo)
		&& FVector::Dist2D(Enemy.GetActorLocation(), Receiver->GetApproach()) <= Range;
}

void UEnemyDockAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Elapsed = 0.f;
	StartedAt = Enemy.GetActorTransform();
	HoldFacing(true);
	Enemy.GetCharacterMovement()->StopMovementImmediately();
	Enemy.GetCharacterMovement()->SetMovementMode(MOVE_None);
	Enemy.FindComponentByClass<UServiceRobotComponent>()->SetDockPhase(EDockPhase::Turning);
}

void UEnemyDockAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	UServiceRobotComponent& Service = *Enemy.FindComponentByClass<UServiceRobotComponent>();
	if (Service.GetDockPhase() == EDockPhase::Inside)
	{
		return; // until the station is done with it
	}
	const ICargoReceiver* Receiver = Cast<ICargoReceiver>(GetTarget());
	if (!Receiver || !Receiver->IsFree())
	{
		Break();
		return;
	}
	Elapsed += DeltaSeconds;
	const FTransform Bay = Receiver->GetBayPlace();
	const FTransform Front(Bay.GetRotation(), Receiver->GetApproach());
	if (Elapsed < TurnTime)
	{
		Place(Enemy, StartedAt, Front, Elapsed / TurnTime);
		return;
	}
	Service.SetDockPhase(EDockPhase::Entering);
	const float Share = FMath::Min(1.f, (Elapsed - TurnTime) / EnterTime);
	Place(Enemy, Front, Bay, Share);
	if (Share >= 1.f)
	{
		GoIn(Enemy);
	}
}

void UEnemyDockAbility::Place(AEnemyCharacter& Enemy, const FTransform& Start, const FTransform& End, const float Share)
{
	const FVector Where = FMath::Lerp(Start.GetLocation(), End.GetLocation(), Share);
	const FQuat Facing = FQuat::Slerp(Start.GetRotation(), End.GetRotation(), Share);
	Enemy.SetActorLocationAndRotation(FVector(FVector2D(Where), Enemy.GetActorLocation().Z), Facing);
}

void UEnemyDockAbility::GoIn(AEnemyCharacter& Enemy)
{
	if (!Cast<ICargoReceiver>(GetTarget())->Absorb(Enemy))
	{
		Break();
		return;
	}
	SetCanBeCanceled(false);
	UAbilitySystemComponent& Gas = *Enemy.GetAbilitySystemComponent();
	Gas.ApplyGameplayEffectToSelf(GetDefault<UEnemyInvulnerableEffect>(), 1.f, Gas.MakeEffectContext());
	Enemy.FindComponentByClass<UServiceRobotComponent>()->SetDockPhase(EDockPhase::Inside);
}

void UEnemyDockAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	UServiceRobotComponent& Service = *Enemy.FindComponentByClass<UServiceRobotComponent>();
	if (Service.GetDockPhase() != EDockPhase::Inside)
	{
		Service.SetDockPhase(EDockPhase::None);
		if (!Enemy.IsDead())
		{
			Enemy.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
}

#if WITH_EDITOR
EDataValidationResult UEnemyDockAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || TurnTime <= 0.f || EnterTime <= 0.f)
	{
		Context.AddError(INVTEXT("Going into a station needs Range, Turn Time and Enter Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

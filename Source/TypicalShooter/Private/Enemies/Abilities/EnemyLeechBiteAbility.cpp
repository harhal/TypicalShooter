#include "Enemies/Abilities/EnemyLeechBiteAbility.h"

#include "Blood/BloodRules.h"
#include "Blood/BloodSettings.h"
#include "Blood/BloodTankComponent.h"
#include "Enemies/Types/EnemyLeech.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Misc/DataValidation.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"

UEnemyLeechBiteAbility::UEnemyLeechBiteAbility()
{
	bAttack = false; // no token of the group (R10)
}

bool UEnemyLeechBiteAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyLeech* Leech = Cast<AEnemyLeech>(&Enemy);
	return Leech && InTarget && InTarget == Leech->GetProvoker() && Super::CanReach(Enemy, InTarget) && IsWayFree(Enemy, *InTarget);
}

void UEnemyLeechBiteAbility::GoTo(const EStep NewStep)
{
	Step = NewStep;
	Elapsed = 0.f;
}

void UEnemyLeechBiteAbility::OnStarted(AEnemyCharacter& Enemy)
{
	GoTo(EStep::WindUp);
	if (const AEnemyLeech* Leech = Cast<AEnemyLeech>(&Enemy))
	{
		Leech->GetTelegraph()->Start(EEnemyTelegraphKind::WindUp, WindUpTime);
	}
}

void UEnemyLeechBiteAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	AEnemyLeech* Leech = Cast<AEnemyLeech>(&Enemy);
	APawn* Victim = Cast<APawn>(GetTarget());
	const UHealthComponent* Health = Victim ? Victim->FindComponentByClass<UHealthComponent>() : nullptr;
	if (!Leech || !Victim || (Health && Health->IsDepleted()))
	{
		Break();
		return;
	}
	Elapsed += DeltaSeconds;
	switch (Step)
	{
	case EStep::WindUp:
		if (Elapsed >= WindUpTime)
		{
			JumpDirection = (Victim->GetActorLocation() - Leech->GetActorLocation()).GetSafeNormal();
			Leech->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			GoTo(EStep::Jump);
		}
		break;
	case EStep::Jump:
		Jump(*Leech, *Victim);
		break;
	case EStep::Hold:
		if (Elapsed >= HoldTime)
		{
			Bite(*Leech, *Victim);
			Leech->ForgetProvoker();
			K2_EndAbility();
		}
		break;
	}
}

void UEnemyLeechBiteAbility::Jump(AEnemyLeech& Leech, APawn& Victim)
{
	if (FVector::Dist(Leech.GetActorLocation(), Victim.GetActorLocation()) <= CatchReach)
	{
		Leech.HoldOn(Victim);
		GoTo(EStep::Hold);
	}
	else if (Elapsed >= JumpTime)
	{
		Break(); // missed
	}
	else
	{
		Leech.GetCharacterMovement<UTSCharacterMovementComponent>()->SetOwnVelocity(JumpSpeed * JumpDirection);
	}
}

void UEnemyLeechBiteAbility::Bite(AEnemyLeech& Leech, const APawn& Victim) const
{
	const UBloodRules* Rules = UBloodSettings::GetRules();
	UHealthComponent* Health = Victim.FindComponentByClass<UHealthComponent>();
	if (Rules && Health)
	{
		// One portion a bite; a part of it costs its part of the price.
		const float Portions = FMath::Min(1.f, Leech.GetTank()->GetRoom());
		Leech.GetTank()->Add(Portions);
		Health->Lose(Portions * Rules->Prices.Bite);
	}
}

void UEnemyLeechBiteAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (AEnemyLeech* Leech = Cast<AEnemyLeech>(&Enemy))
	{
		Leech->GetTelegraph()->Cancel();
		Leech->LetGo();
		UTSCharacterMovementComponent* Movement = Leech->GetCharacterMovement<UTSCharacterMovementComponent>();
		if (Movement->MovementMode == MOVE_Flying)
		{
			Movement->SetOwnVelocity(FVector::ZeroVector); // a push goes on
			Movement->SetMovementMode(MOVE_Falling);
		}
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyLeechBiteAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || JumpSpeed <= 0.f || JumpTime <= 0.f || CatchReach <= 0.f)
	{
		Context.AddError(INVTEXT("The jump catches nobody: Range, Jump Speed, Jump Time, Catch Reach."));
	}
	if (WindUpTime <= 0.f || HoldTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the bite: Wind Up Time, Hold Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

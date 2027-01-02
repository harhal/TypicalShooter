#include "Enemies/Abilities/EnemyHostLeapAbility.h"

#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "Enemies/Types/TieHosts.h"
#include "Misc/DataValidation.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "OfficeWorkers/OfficeWorker.h"

UEnemyHostLeapAbility::UEnemyHostLeapAbility()
{
	bAttack = false; // it hurts nobody: no token of the group
}

bool UEnemyHostLeapAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy);
	const AOfficeWorker* Worker = Cast<AOfficeWorker>(InTarget);
	return Parasite && !Parasite->GetHost() && Worker && TieHosts::IsFree(*Worker) && Super::CanReach(Enemy, InTarget) && IsWayFree(Enemy, *InTarget);
}

void UEnemyHostLeapAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Elapsed = 0.f;
	if (const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy))
	{
		Parasite->GetTelegraph()->Start(EEnemyTelegraphKind::WindUp, WindUpTime);
	}
}

void UEnemyHostLeapAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy);
	AOfficeWorker* Worker = Cast<AOfficeWorker>(GetTarget());
	if (!Parasite || !Worker || !TieHosts::IsFree(*Worker))
	{
		Break(); // another one was faster
		return;
	}
	Elapsed += DeltaSeconds;
	if (Elapsed >= WindUpTime)
	{
		Jump(*Parasite, *Worker);
	}
}

void UEnemyHostLeapAbility::Jump(AEnemyTieParasite& Parasite, AOfficeWorker& Worker)
{
	UTSCharacterMovementComponent* Movement = Parasite.GetCharacterMovement<UTSCharacterMovementComponent>();
	const FVector ToSeat = Parasite.GetSeatOn(Worker) - Parasite.GetActorLocation();
	if (ToSeat.Size() <= CatchReach)
	{
		Parasite.ClimbOn(Worker);
		K2_EndAbility();
	}
	else if (Elapsed >= WindUpTime + JumpTime)
	{
		Break(); // did not get there
	}
	else
	{
		if (Movement->MovementMode != MOVE_Flying)
		{
			Movement->SetMovementMode(MOVE_Flying);
		}
		Movement->SetOwnVelocity(JumpSpeed * ToSeat.GetSafeNormal());
	}
}

void UEnemyHostLeapAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy))
	{
		Parasite->GetTelegraph()->Cancel();
	}
	UTSCharacterMovementComponent* Movement = Enemy.GetCharacterMovement<UTSCharacterMovementComponent>();
	if (Movement->MovementMode == MOVE_Flying)
	{
		Movement->SetOwnVelocity(FVector::ZeroVector); // a push goes on
		Movement->SetMovementMode(MOVE_Falling);
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyHostLeapAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || JumpSpeed <= 0.f || JumpTime <= 0.f || CatchReach <= 0.f)
	{
		Context.AddError(INVTEXT("The jump gets on nobody: Range, Jump Speed, Jump Time, Catch Reach."));
	}
	if (WindUpTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player does not see the jump coming: Wind Up Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif

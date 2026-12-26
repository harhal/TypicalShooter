#include "Enemies/Abilities/EnemyTelegraphTask.h"

#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/Actor.h"

UEnemyTelegraphTask* UEnemyTelegraphTask::TelegraphAndWait(UGameplayAbility* OwningAbility, const EEnemyTelegraphKind Kind,
	const float Duration, const FVector Location, AActor* Target)
{
	UEnemyTelegraphTask* Task = NewAbilityTask<UEnemyTelegraphTask>(OwningAbility);
	Task->Kind = Kind;
	Task->Duration = Duration;
	Task->Location = Location;
	Task->Target = Target;
	return Task;
}

void UEnemyTelegraphTask::Activate()
{
	const AActor* Enemy = GetAvatarActor();
	Telegraph = Enemy ? Enemy->FindComponentByClass<UEnemyTelegraphComponent>() : nullptr;
	if (!Telegraph)
	{
		EndTask();
		return;
	}
	Telegraph->GetFinishedDelegate().AddUObject(this, &UEnemyTelegraphTask::HandleFinished);
	Telegraph->Start(Kind, Duration, Location, Target);
	bRunning = true;
}

void UEnemyTelegraphTask::HandleFinished(const EEnemyTelegraphKind FinishedKind)
{
	if (bRunning && FinishedKind == Kind)
	{
		bRunning = false;
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnFinished.Broadcast();
		}
		EndTask();
	}
}

void UEnemyTelegraphTask::OnDestroy(const bool bInOwnerFinished)
{
	if (Telegraph)
	{
		Telegraph->GetFinishedDelegate().RemoveAll(this);
		if (bRunning)
		{
			Telegraph->Cancel();
		}
	}
	bRunning = false;
	Super::OnDestroy(bInOwnerFinished);
}

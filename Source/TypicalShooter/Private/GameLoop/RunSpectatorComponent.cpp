#include "GameLoop/RunSpectatorComponent.h"

#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunSession.h"
#include "GameLoop/SpectatorTargets.h"

URunSpectatorComponent::URunSpectatorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

URunSpectatorComponent* URunSpectatorComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<URunSpectatorComponent>() : nullptr;
}

bool URunSpectatorComponent::IsSpectating() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const UPlayerLifeComponent* Life = Controller ? UPlayerLifeComponent::Find(Controller->GetPawn()) : nullptr;
	return Life && Life->IsDead();
}

void URunSpectatorComponent::RequestStep(const int32 Step)
{
	if (GetOwner()->HasAuthority())
	{
		Watch(Step);
	}
	else
	{
		ServerStep(Step);
	}
}

void URunSpectatorComponent::ServerStep_Implementation(const int32 Step)
{
	Watch(Step);
}

void URunSpectatorComponent::Watch(const int32 Step)
{
	APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const URunSession* Session = URunSession::Get(this);
	if (!Controller || !Session || !IsSpectating())
	{
		return;
	}
	if (AActor* Target = SpectatorTargets::Next(Session->GetAlivePlayers(), Controller->GetViewTarget(), Step))
	{
		Controller->SetViewTarget(Target);
	}
}

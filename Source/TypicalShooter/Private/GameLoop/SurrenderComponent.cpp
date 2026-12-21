#include "GameLoop/SurrenderComponent.h"

#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "TypicalShooter.h"

USurrenderComponent::USurrenderComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

USurrenderComponent* USurrenderComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<USurrenderComponent>() : nullptr;
}

UPlayerLifeComponent* USurrenderComponent::FindOwnLife() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? UPlayerLifeComponent::Find(Controller->GetPawn()) : nullptr;
}

bool USurrenderComponent::CanSurrender() const
{
	const UPlayerLifeComponent* Life = FindOwnLife();
	return Life && Life->IsMortal() && !Life->IsDead();
}

void USurrenderComponent::ClockOut()
{
	if (!CanSurrender())
	{
		return;
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s clocks out"), *GetNameSafe(GetOwner()));
	if (GetOwner()->HasAuthority())
	{
		Surrender();
	}
	else
	{
		ServerSurrender();
	}
}

void USurrenderComponent::ServerSurrender_Implementation()
{
	Surrender();
}

void USurrenderComponent::Surrender() const
{
	if (UPlayerLifeComponent* Life = FindOwnLife(); Life && Life->IsMortal())
	{
		Life->Die();
	}
}

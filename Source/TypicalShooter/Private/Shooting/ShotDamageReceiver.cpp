#include "Shooting/ShotDamageReceiver.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Shooting/HealthComponent.h"

bool IShotDamageReceiver::DealDamage(AActor* Actor, const FShotDamage& Damage, const FHitResult& Hit)
{
	const TWeakObjectPtr<const UHealthComponent> Health = Actor ? Actor->FindComponentByClass<UHealthComponent>() : nullptr;
	const bool bWasAlive = Health.IsValid() && !Health->IsDepleted();
	if (IShotDamageReceiver* Receiver = FindOnActor(Actor))
	{
		Receiver->ReceiveShotDamage(Damage, Hit);
	}
	return bWasAlive && Health.IsValid() && Health->IsDepleted();
}

IShotDamageReceiver* IShotDamageReceiver::FindOnActor(const AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (IShotDamageReceiver* Receiver = Cast<IShotDamageReceiver>(Component))
		{
			return Receiver;
		}
	}
	return nullptr;
}

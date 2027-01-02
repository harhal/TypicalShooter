#include "Push/Push.h"

#include "Carry/HandsComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "Push/PushMovement.h"
#include "Push/PushReceiver.h"
#include "Push/PushRelayComponent.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"

void FPush::ApplyTo(AActor& Target) const
{
	if (!Target.HasAuthority())
	{
		return;
	}
	const FVector Velocity = Direction.GetSafeNormal2D() * Strength;
	if (UPushableComponent* Pushable = Target.FindComponentByClass<UPushableComponent>())
	{
		Pushable->Take(*this);
	}
	else if (ACharacter* Character = Cast<ACharacter>(&Target))
	{
		const UPushSettings* Settings = GetDefault<UPushSettings>();
		if (UHandsComponent* Hands = UHandsComponent::Find(Character); Hands && Strength >= Settings->KnockOutStrength)
		{
			Hands->Drop();
		}
		PushMovement::Start(*Character, Velocity, Lift, Settings->Rules.PushDuration);
		if (UPushRelayComponent* Relay = Character->FindComponentByClass<UPushRelayComponent>())
		{
			Relay->Tell(Velocity, Lift, Settings->Rules.PushDuration);
		}
	}
	else if (IPushReceiver* Receiver = Target.FindComponentByInterface<IPushReceiver>())
	{
		Receiver->ReceivePush(*this);
	}
	else if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Target.GetRootComponent()); Body && Body->IsSimulatingPhysics())
	{
		Body->AddImpulse(Velocity + FVector::UpVector * Lift, NAME_None, true);
	}
}

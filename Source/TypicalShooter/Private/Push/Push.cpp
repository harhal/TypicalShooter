#include "Push/Push.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "Push/PushMovement.h"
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
		PushMovement::Start(*Character, Velocity, Lift, GetDefault<UPushSettings>()->Rules.PushDuration);
	}
	else if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Target.GetRootComponent()); Body && Body->IsSimulatingPhysics())
	{
		Body->AddImpulse(Velocity + FVector::UpVector * Lift, NAME_None, true);
	}
}

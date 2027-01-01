// Tells the client of a pushed player about the push (push and stun R18): it runs the same push in its own predicted movement instead of
// hearing of every step by a correction. The server stays right: its corrections bring both to the same moment of the push.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PushRelayComponent.generated.h"

UCLASS(ClassGroup = (Push), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPushRelayComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPushRelayComponent();

	/** Server: PushMovement::Start has just been called with these. */
	void Tell(const FVector& Velocity, float Lift, float Duration);

private:
	/** ClientTime: the last of its moves the server had made before the push, by the clock of these moves. */
	UFUNCTION(Client, Reliable)
	void ClientPushed(FVector_NetQuantize10 Velocity, float Lift, float Duration, float ClientTime);
};

// A component that takes the pushes its actor cannot take itself (an office worker with somebody on the neck): FPush::ApplyTo asks it
// where the actor has nothing of its own to be pushed by.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PushReceiver.generated.h"

struct FPush;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPushReceiver : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API IPushReceiver
{
	GENERATED_BODY()

public:
	/** Server. */
	virtual void ReceivePush(const FPush& Push) = 0;
};

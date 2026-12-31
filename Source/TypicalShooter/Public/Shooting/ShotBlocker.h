// A collider that may stop shots (BossCentaur R5): a shot that hits it does no damage and flies no further, a piercing one
// neither. The projectile asks it on every machine; the server tells it that it stopped one.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ShotBlocker.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UShotBlocker : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API IShotBlocker
{
	GENERATED_BODY()

public:
	virtual bool BlocksShots() const = 0;

	/** Server: it stopped a shot at Location. */
	virtual void NotifyShotBlocked(const FVector& Location) = 0;
};

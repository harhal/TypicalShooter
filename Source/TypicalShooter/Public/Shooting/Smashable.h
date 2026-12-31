// What a heavy blow breaks whatever its durability (BossCentaur R12): the boss's bucket and ram ask what they run into.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Smashable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USmashable : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API ISmashable
{
	GENERATED_BODY()

public:
	/** Would Smash break it now. */
	virtual bool CanBeSmashed() const = 0;

	/** Server: breaks it now; false: it withstands the blow, or is broken already. */
	virtual bool Smash() = 0;
};

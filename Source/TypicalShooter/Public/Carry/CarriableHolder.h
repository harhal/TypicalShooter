// Something with places for carriable things that a player takes out and puts in by hand, one by one (NeoPlasma R13, R16): a NeoPlasma
// container, the tanks of a beaten boss.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CarriableHolder.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCarriableHolder : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API ICarriableHolder
{
	GENERATED_BODY()

public:
	/** Every machine: there is something to take out for Taker. */
	virtual bool Offers(const AActor& Taker) const = 0;

	/** Every machine: a free place for Thing, which Carrier has in the hands. */
	virtual bool Accepts(const AActor& Thing, const AActor& Carrier) const = 0;

	/** Server: takes one thing (an ICarriable) out for Taker, whose hands are empty. Null: nothing is left. */
	virtual AActor* TakeOut(const AActor& Taker) = 0;

	/** Server: Thing, which it accepts, is inside from now on; the actor is gone. */
	virtual void PutIn(AActor& Thing, const AActor& Carrier) = 0;
};

// Something with carriable things inside that a player takes out one by one, straight into the hands (NeoPlasma R13): the tanks of
// a beaten boss.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CarriableSource.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCarriableSource : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API ICarriableSource
{
	GENERATED_BODY()

public:
	/** Server: takes one thing (an ICarriable) out for Taker, whose hands are empty. Null: nothing is left. */
	virtual AActor* TakeOut(const AActor& Taker) = 0;
};

// A thing a player can carry in the hands (NeoPlasma R5). The hands (UHandsComponent) know nothing else about it.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Carriable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCarriable : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API ICarriable
{
	GENERATED_BODY()

public:
	/** Server: in somebody's hands from now on, or on its own again. In the hands it neither moves nor collides by itself; it tells its clients. */
	virtual void SetCarried(bool bCarried) = 0;
};

// What a NeoPlasma blast leaves on the floor (NeoPlasma R4a): burning plasma. The core that went off spills it and knows no more
// about it than this.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NeoPlasmaPool.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UNeoPlasmaPool : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API INeoPlasmaPool
{
	GENERATED_BODY()

public:
	/** Server, before it begins play: Source is credited with its damage, Spared walks through unhurt. */
	virtual void Spill(AActor* Source, const AActor* Spared) = 0;
};

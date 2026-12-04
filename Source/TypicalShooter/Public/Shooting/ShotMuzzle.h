// An avatar that knows where its shots leave the weapon (Docs/Features/Locomotion.md, R13): FShotAim asks it first,
// before the "Muzzle"-tagged component.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ShotMuzzle.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UShotMuzzle : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API IShotMuzzle
{
	GENERATED_BODY()

public:
	/** World point the shots start from; false = no muzzle now (fall back to the "Muzzle"-tagged component). */
	virtual bool FindShotMuzzle(FVector& OutLocation) const = 0;
};

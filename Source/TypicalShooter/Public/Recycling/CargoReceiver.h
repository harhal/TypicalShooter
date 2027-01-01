// Where a robot brings its cargo (ServiceRobots R1, R5): says whether it takes that one. Robots know nothing else about it.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CargoReceiver.generated.h"

class UCargoComponent;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCargoReceiver : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API ICargoReceiver
{
	GENERATED_BODY()

public:
	/** Every machine: the robot fits and has something for it, now or when it is free again. */
	virtual bool Accepts(const UCargoComponent& Cargo) const = 0;

	/** Where a robot inside stands, its front to the outside; on the floor. */
	virtual FTransform GetBayPlace() const = 0;

	/** Where a robot turns its back to the bay before it goes in; on the floor. */
	virtual FVector GetApproach() const = 0;

	/** Every machine: nobody is inside. */
	virtual bool IsFree() const = 0;

	/** Server: Robot, whose cargo it accepts, is inside from now on and never comes back. False: it does not go in. */
	virtual bool Absorb(AActor& Robot) = 0;
};

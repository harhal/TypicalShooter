// Grey box laser props (CoreEditor R8): the static parts of the laser structure, an emitter and a catcher facing each other
// across Free cells. No behaviour yet (the laser itself is deferred, CoreEditor R7): they only stand where the beam will be.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyLaserProps.generated.h"

/** A post with a lens head towards +X, in the middle of its cell. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyLaserEmitter : public ALevelGreyBox
{
	GENERATED_BODY()
public:
	ALevelGreyLaserEmitter();

	/** Height of the beam over the floor. */
	static constexpr double BeamHeight = 110.0;

protected:
	virtual void BuildGeometry() override;
};

/** A post with a square frame towards +X that takes the beam. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyLaserCatcher : public ALevelGreyBox
{
	GENERATED_BODY()
public:
	ALevelGreyLaserCatcher();

protected:
	virtual void BuildGeometry() override;
};

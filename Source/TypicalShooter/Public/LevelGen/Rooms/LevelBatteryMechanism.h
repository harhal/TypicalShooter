// A mechanism that takes a charged battery instead of a soul (TileStates R34): batteries are sold, so it is the easier one.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelBatteryMechanism.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelBatteryMechanism : public ALevelMechanism
{
	GENERATED_BODY()

public:
	ALevelBatteryMechanism(const FObjectInitializer& ObjectInitializer);
};

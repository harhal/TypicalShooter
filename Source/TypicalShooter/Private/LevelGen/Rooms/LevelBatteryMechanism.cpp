#include "LevelGen/Rooms/LevelBatteryMechanism.h"

#include "LevelGen/States/LevelStateComponent.h"

ALevelBatteryMechanism::ALevelBatteryMechanism(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Resource = EPowerSourceRefill::Battery;
	GetStates()->Effort = 2;
}

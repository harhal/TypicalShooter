// What a robot does at the place of a station (SmartObjects want every slot to say that): it goes in, its dock ability knows how.

#pragma once

#include "SmartObjectDefinition.h"
#include "RecyclingBayDefinition.generated.h"

UCLASS()
class TYPICALSHOOTER_API URecyclingBayDefinition : public USmartObjectBehaviorDefinition
{
	GENERATED_BODY()
};

// Infinite effect on a human in the scavenger's grip (ServiceRobots R17e): cannot walk or jump. They still shoot and dodge.

#pragma once

#include "GameplayEffect.h"
#include "GrippedEffect.generated.h"

UCLASS()
class TYPICALSHOOTER_API UGrippedEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGrippedEffect();
};

// One period of the status "plasmed" (IchorAndBomb R18): its damage goes to whatever takes shots on the target, so the target's shield and
// armor count.

#pragma once

#include "GameplayEffectExecutionCalculation.h"
#include "PlasmedDamageExecution.generated.h"

UCLASS()
class TYPICALSHOOTER_API UPlasmedDamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};

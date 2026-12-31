// Its owner bleeds when hurt (BloodAndLeech R1, R2): the health that damage takes away becomes blood on the floor; small wounds
// add up first. Burns do not bleed; health given away or sucked out goes past damage and spills nothing.

#pragma once

#include "Components/ActorComponent.h"
#include "BleedingComponent.generated.h"

struct FGameplayTagContainer;

UCLASS(ClassGroup = (Blood), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UBleedingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBleedingComponent();

protected:
	virtual void BeginPlay() override;

private:
	void HandleHurt(float LostHealth, const FGameplayTagContainer& Tags);

	/** Portions lost but not on the floor yet. */
	float Pending = 0.f;
};

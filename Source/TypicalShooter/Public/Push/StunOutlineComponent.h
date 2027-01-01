// Outlines its stunned owner on every machine (push and stun R20): marks the body in the custom stencil while IStun_Model of the
// owner says it is stunned, blinks with the stun bar before the end. The post process draws the outline.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StunOutlineComponent.generated.h"

class IStun_Model;

UCLASS(ClassGroup = (Push), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UStunOutlineComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStunOutlineComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	IStun_Model* FindStun() const;
	/** Ticks only while there is a stun. */
	void Refresh();

	bool bOutlined = false;
};

// What sets NeoPlasma off (NeoPlasma R4, R4b): damage that reaches a loose core or a container, from a shot or from a blast.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Shooting/ShotDamageReceiver.h"
#include "NeoPlasmaTriggerComponent.generated.h"

DECLARE_DELEGATE_ThreeParams(FNeoPlasmaTriggered, AActor* /*Source*/, float /*Damage*/, bool /*bByBlast*/);

UCLASS()
class TYPICALSHOOTER_API UNeoPlasmaTriggerComponent : public UActorComponent, public IShotDamageReceiver
{
	GENERATED_BODY()

public:
	/** Server. */
	FNeoPlasmaTriggered& GetTriggered() { return Triggered; }

	virtual void ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit) override;

private:
	FNeoPlasmaTriggered Triggered;
};

// What makes a loose NeoPlasma core go off (NeoPlasma R4): any damage that reaches it, from a shot or from a blast.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Shooting/ShotDamageReceiver.h"
#include "NeoPlasmaTriggerComponent.generated.h"

DECLARE_DELEGATE_TwoParams(FNeoPlasmaTriggered, AActor* /*Source*/, bool /*bByBlast*/);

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

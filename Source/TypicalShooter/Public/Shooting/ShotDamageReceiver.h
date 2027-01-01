// Interface for components that take damage from shots (GAS actors, breakable walls, ...).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ShotDamageReceiver.generated.h"

struct FHitResult;
struct FShotDamage;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UShotDamageReceiver : public UInterface
{
	GENERATED_BODY()
};

class TYPICALSHOOTER_API IShotDamageReceiver
{
	GENERATED_BODY()

public:
	/** Applies Damage from a hit. Server only. */
	virtual void ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit) = 0;

	/** Every machine: shots do nothing to it now; one that hits it does not fly on and is no hit for the shooter. */
	virtual bool IsProtected() const { return false; }

	/** Server: Damage to whoever Actor is. True if it ran out of health of this; what has no health component never dies. */
	static bool DealDamage(AActor* Actor, const FShotDamage& Damage, const FHitResult& Hit);

	/** First component of Actor implementing this interface, or nullptr. */
	static IShotDamageReceiver* FindOnActor(const AActor* Actor);
};

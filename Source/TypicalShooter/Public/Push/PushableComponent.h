// Makes its character pushable up to a limit and stunnable (push and stun R1-R5, R7): accepts a push by the numbers of its type,
// moves the character by what was accepted, builds the rest up as stun and tells when it stuns. What a stunned one does not do
// is the owner's business.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Push/PushMeter.h"
#include "Push/PushRules.h"
#include "Push/StunMeter.h"
#include "PushableComponent.generated.h"

struct FPush;

/** Is the owner one to be pushed now (not dead, not invulnerable)? */
DECLARE_DELEGATE_RetVal(bool, FCanBePushed);

/** Stunned for Duration seconds. */
DECLARE_MULTICAST_DELEGATE_OneParam(FPushStunned, float);

UCLASS(ClassGroup = (Push), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPushableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Per type, set in its blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push and Stun")
	FPushableSettings Settings;

	/** Server: takes what its type accepts of Push; the rest and the stun of the hit build up. */
	void Take(const FPush& Push);

	/** Server: what has built up, the stun and its guard are over (R12). */
	void ResetStun() { StunMeter = FStunMeter(); }

	/** Server. */
	FPushStunned& GetStunnedDelegate() { return StunnedDelegate; }

	/** The owner's say; always, if not bound. */
	FCanBePushed CanBePushed;

#if WITH_EDITOR
	/** Resistances are shares; who can be pushed or stunned has a limit, a threshold and a duration. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

private:
	FPushMeter PushMeter;
	FStunMeter StunMeter;
	FPushStunned StunnedDelegate;
};

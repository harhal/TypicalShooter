// Makes its character pushable up to a limit (push and stun R1-R5): accepts a push by the numbers of its type and moves the
// character by what was accepted.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Push/PushMeter.h"
#include "Push/PushRules.h"
#include "PushableComponent.generated.h"

struct FPush;

/** Is the owner one to be pushed now (not dead, not invulnerable)? */
DECLARE_DELEGATE_RetVal(bool, FCanBePushed);

UCLASS(ClassGroup = (Push), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPushableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Per type, set in its blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push and Stun")
	FPushableSettings Settings;

	/** Server: takes what its type accepts of Push. */
	void Take(const FPush& Push);

	/** The owner's say; always, if not bound. */
	FCanBePushed CanBePushed;

#if WITH_EDITOR
	/** Resistances are shares; who can be pushed or stunned has a limit, a threshold and a duration. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

private:
	FPushMeter PushMeter;
};

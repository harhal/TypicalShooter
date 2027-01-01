// Character movement of the player and the enemies (Docs/Features/Locomotion.md, "Ядро и точки расширения").
// Movement states (sprinting now; crouching, sliding... later) are Movement.State.* tags: while a state is active its
// entry in StateModifiers scales the max speed and acceleration. A new state = a new tag + a table entry.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagContainer.h"
#include "TSCharacterMovementComponent.generated.h"

/** How an active movement state changes the movement. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FMovementStateModifiers
{
	GENERATED_BODY()

	/** Multiplies the max speed of the current movement mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement State", meta = (ClampMin = "0"))
	float SpeedMultiplier = 1.f;

	/** Multiplies the max acceleration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement State", meta = (ClampMin = "0"))
	float AccelerationMultiplier = 1.f;
};

UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UTSCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UTSCharacterMovementComponent();

	/** Modifiers per movement state; a state without an entry changes nothing. Several active states multiply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement States", meta = (Categories = "Movement.State"))
	TMap<FGameplayTag, FMovementStateModifiers> StateModifiers;

	/** Asks for a movement state (abilities do it). It is active while requested and its conditions hold
	 *  (CanEnterState), re-evaluated before every move; predicted states travel in the saved moves (MovementStateFlags). */
	void SetStateRequested(FGameplayTag State, bool bRequested);

	const FGameplayTagContainer& GetRequestedStates() const { return RequestedStates; }

	/** Restores the requests of a saved move (client replay). */
	void SetRequestedStates(const FGameplayTagContainer& States) { RequestedStates = States; }

	/** Turns a movement state on / off directly, bypassing requests; overwritten by the next move for requested-driven states. */
	void SetStateActive(FGameplayTag State, bool bActive);

	UFUNCTION(BlueprintPure, Category = "Movement States")
	bool IsStateActive(FGameplayTag State) const { return ActiveStates.HasTagExact(State); }

	const FGameplayTagContainer& GetActiveStates() const { return ActiveStates; }

	/** Sprint works only while the movement input is within this angle of the character's forward, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement States|Sprint", meta = (ClampMin = "0", ClampMax = "180"))
	float SprintMaxInputAngle = 0.f;

	/** The velocity without the pushes still going (additive root motion): what the character does itself. */
	FVector GetOwnVelocity() const;

	/** Code that sets the velocity itself (a dash, a flight) sets it here: the pushes still going stay on top. */
	void SetOwnVelocity(const FVector& NewVelocity);

	/** Stops what the character does itself, also when the engine calls it (a path ends or is broken off): the pushes still going and a
	 *  fall or a throw go on. Without a movement mode everything stops. */
	virtual void StopMovementImmediately() override;

	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

protected:
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;

	/** Conditions of a requested state; states without conditions are always allowed. */
	virtual bool CanEnterState(FGameplayTag State) const;

private:
	/** Active = requested and its conditions hold now; states set directly and never requested are left alone. */
	void RefreshActiveStates();
	bool CanSprint() const;

	/** Product of the modifiers of all active states. */
	FMovementStateModifiers CombineActiveModifiers() const;

	FGameplayTagContainer ActiveStates;
	FGameplayTagContainer RequestedStates;
	/** Requests seen by the last refresh: their states end when the request is withdrawn. */
	FGameplayTagContainer WasRequested;
};

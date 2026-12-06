// The character's shield (receiver abilities R17-R19): raised by the shield ability, it stops incoming damage with its
// behavior before armor; it goes down when its capacity is spent or its time is up, and the shield slot then cools down.
// State is set on the server and replicated for the HUD.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Shield/ShieldTypes.h"
#include "ShieldComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FShieldStateChangedDelegate);

UCLASS(ClassGroup = (Shield), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UShieldComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShieldComponent();

	/** Server: raises the shield with Snapshot; does nothing while it is up. */
	void Raise(const FShieldSnapshot& Snapshot);
	/** Server: lowers the shield and starts the shield slot's cooldown. */
	void Lower();

	/** Server: what of Damage passes the shield (all of it while the shield is down). */
	FShotDamage Absorb(const FShotDamage& Damage);

	bool IsUp() const { return bUp; }
	float GetCapacity() const { return Capacity; }
	float GetMaxCapacity() const { return MaxCapacity; }
	/** Seconds until the raised shield goes down by time, 0 while down. */
	float GetRemainingTime() const;
	float GetDuration() const { return Duration; }

	/** Fires when the shield goes up or down or its capacity changes (server and clients). */
	FShieldStateChangedDelegate& GetStateChangedDelegate() { return StateChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	double GetServerTime() const;

	UFUNCTION()
	void OnRep_State();

	FShieldStateChangedDelegate StateChangedDelegate;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	bool bUp = false;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	float Capacity = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	float MaxCapacity = 0.f;

	UPROPERTY(Replicated)
	float Duration = 0.f;

	/** Server world time the raised shield goes down. */
	UPROPERTY(Replicated)
	double EndTime = 0.0;

	/** Behavior and cooldown of the raised shield (server). */
	UPROPERTY()
	FShieldSnapshot Raised;

	FTimerHandle DurationTimer;
};

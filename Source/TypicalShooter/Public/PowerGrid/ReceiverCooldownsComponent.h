// Cooldowns of the receiver slots (receiver abilities R16, R17): kept on the character, not in the ability, so moving a
// receiver out and back does not reset them. Started on the server, replicated for the HUD (R19).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PowerGrid/ReceiverSlots.h"
#include "ReceiverCooldownsComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FReceiverCooldownsChangedDelegate);

USTRUCT()
struct FReceiverCooldown
{
	GENERATED_BODY()

	/** Server world time the slot is ready again. */
	UPROPERTY()
	double EndTime = 0.0;

	UPROPERTY()
	float Duration = 0.f;
};

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UReceiverCooldownsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UReceiverCooldownsComponent();

	/** Server: Slot is not ready for Seconds from now. */
	void StartCooldown(EReceiverSlot Slot, float Seconds);

	/** Seconds until Slot is ready, 0 if ready. */
	float GetRemaining(EReceiverSlot Slot) const;
	/** Length of Slot's current (or last) cooldown, seconds. */
	float GetDuration(EReceiverSlot Slot) const;
	bool IsReady(EReceiverSlot Slot) const { return GetRemaining(Slot) <= 0.f; }

	/** Seconds of Cooldown left at server time Now, never more than its duration (a client's server time lags at first). */
	static float GetRemainingAt(const FReceiverCooldown& Cooldown, double Now);

	/** Fires when a cooldown starts (server; clients on replication). Not when it ends - that is a matter of time. */
	FReceiverCooldownsChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** Server world time (clients: the game state's estimate; worlds without a game state: local time). */
	double GetServerTime() const;

	UFUNCTION()
	void OnRep_Cooldowns();

	FReceiverCooldownsChangedDelegate ChangedDelegate;

	/** One per EReceiverSlot. */
	UPROPERTY(ReplicatedUsing = OnRep_Cooldowns)
	TArray<FReceiverCooldown> Cooldowns;
};

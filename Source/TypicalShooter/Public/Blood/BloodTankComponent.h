// A tank for blood (BloodAndLeech R5, R6, R9): how much is in it, on every machine. Who fills and empties it is the owner's
// business.

#pragma once

#include "Components/ActorComponent.h"
#include "BloodTankComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FBloodTankChangedNative);

UCLASS(ClassGroup = (Blood), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UBloodTankComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBloodTankComponent();

	/** Portions it holds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Blood", meta = (ClampMin = "0"))
	float Capacity = 0.f;

	UFUNCTION(BlueprintPure, Category = "Blood")
	float GetPortions() const { return Portions; }

	UFUNCTION(BlueprintPure, Category = "Blood")
	float GetRoom() const { return FMath::Max(0.f, Capacity - Portions); }

	/** 0-1. */
	UFUNCTION(BlueprintPure, Category = "Blood")
	float GetFilledShare() const { return Capacity > 0.f ? Portions / Capacity : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Blood")
	bool IsFull() const { return GetRoom() <= UE_KINDA_SMALL_NUMBER; }

	/** Server: what does not fit is lost. */
	void Add(float Amount);

	/** Server: takes everything out. */
	float TakeAll();

	/** Every machine: there is more or less in it. */
	FBloodTankChangedNative& GetChangedDelegate() { return ChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Portions() { ChangedDelegate.Broadcast(); }

	UPROPERTY(ReplicatedUsing = OnRep_Portions)
	float Portions = 0.f;

	FBloodTankChangedNative ChangedDelegate;
};

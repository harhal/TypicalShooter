// What a service robot carries (ServiceRobots R3, R15, R18): how much of what, on every machine. Its tank, the station and the vacuum
// read it; they know nothing of the kinds of robots. Who fills it is the owner's business.

#pragma once

#include "Components/ActorComponent.h"
#include "Recycling/RecyclingRules.h"
#include "CargoComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FCargoChangedNative);

UCLASS(ClassGroup = (Recycling), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UCargoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCargoComponent();

	/** Units it holds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cargo", meta = (ClampMin = "0"))
	float Capacity = 0.f;

	/** The bay of a station its owner fits into. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cargo", meta = (Categories = "Bay"))
	FGameplayTag BayShape;

	/** In the order the kinds came in. */
	UFUNCTION(BlueprintPure, Category = "Cargo")
	const TArray<FCargoUnits>& GetHeld() const { return Held; }

	UFUNCTION(BlueprintPure, Category = "Cargo")
	float GetAmount() const;

	UFUNCTION(BlueprintPure, Category = "Cargo")
	float GetRoom() const { return FMath::Max(0.f, Capacity - GetAmount()); }

	UFUNCTION(BlueprintPure, Category = "Cargo")
	bool IsEmpty() const { return GetAmount() <= UE_KINDA_SMALL_NUMBER; }

	UFUNCTION(BlueprintPure, Category = "Cargo")
	bool IsFull() const { return GetRoom() <= UE_KINDA_SMALL_NUMBER; }

	/** Server: as much as fits; returns how much that was. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Cargo")
	float Add(const FGameplayTag& Kind, float Amount);

	/** Server: takes everything out. */
	TArray<FCargoUnits> TakeAll();

	/** Every machine: there is more or less in it. */
	FCargoChangedNative& GetChangedDelegate() { return ChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Held() { ChangedDelegate.Broadcast(); }

	UPROPERTY(ReplicatedUsing = OnRep_Held)
	TArray<FCargoUnits> Held;

	FCargoChangedNative ChangedDelegate;
};

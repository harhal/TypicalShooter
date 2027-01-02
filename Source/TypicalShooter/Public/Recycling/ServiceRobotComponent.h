// What the service robots have in common (ServiceRobots R7-R15): the station they bring their cargo to and how they go into it. The
// owner decides when; what it looks like: its blueprint.

#pragma once

#include "Components/ActorComponent.h"
#include "Recycling/BayClaim.h"
#include "ServiceRobotComponent.generated.h"

class UCargoComponent;

/** Going into a station. */
UENUM(BlueprintType)
enum class EDockPhase : uint8
{
	None,
	/** Turns its back to the bay. */
	Turning,
	Entering,
	/** It never comes out. */
	Inside
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDockPhaseChanged, EDockPhase, Phase);

UCLASS(ClassGroup = (Recycling), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UServiceRobotComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UServiceRobotComponent();

	/** It knows of no station or remains farther away than this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Service Robot", meta = (ClampMin = "0", Units = "cm"))
	float SearchDistance = 0.f;

	/** While all stations are taken it stays this close to one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Service Robot", meta = (ClampMin = "0", Units = "cm"))
	float WaitDistance = 0.f;

	/** Server: the station to go to with Cargo: one that is claimed for it, else, all being taken, the nearest until it is close. */
	AActor* ChooseStation(const UCargoComponent& Cargo);

	/** Server: it has something else to do, or is dead. */
	void LeaveStation() { Claim.Release(); }

	/** Server: Station is claimed for it. */
	bool HasClaimed(const AActor* Station) const { return Station && Claim.GetReceiver() == Station; }

	UFUNCTION(BlueprintPure, Category = "Service Robot")
	EDockPhase GetDockPhase() const { return DockPhase; }

	/** Server. */
	void SetDockPhase(EDockPhase Phase);

	/** Every machine. */
	UPROPERTY(BlueprintAssignable, Category = "Service Robot")
	FDockPhaseChanged OnDockPhaseChanged;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_DockPhase() { OnDockPhaseChanged.Broadcast(DockPhase); }

	UPROPERTY(ReplicatedUsing = OnRep_DockPhase)
	EDockPhase DockPhase = EDockPhase::None;

	FBayClaim Claim;
};

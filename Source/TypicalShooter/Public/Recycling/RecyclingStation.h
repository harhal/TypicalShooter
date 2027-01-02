// A recycling station (ServiceRobots R1-R6): a robot goes into its bay and is gone with its cargo; what was made of it waits in the
// tray for any player. The server decides, every machine shows it. How it looks and sounds: its blueprint.

#pragma once

#include "GameFramework/Actor.h"
#include "AI/Navigation/NavAgentInterface.h"
#include "Recycling/CargoReceiver.h"
#include "Recycling/RecyclingRules.h"
#include "RecyclingStation.generated.h"

class AItemsContainer;
class UItemDefinition;
class URecyclingStationType;
class USmartObjectComponent;

/** Arrives as a whole. */
USTRUCT()
struct FRecyclingStationState
{
	GENERATED_BODY()

	UPROPERTY()
	bool bProcessing = false;

	/** Server time, s. */
	UPROPERTY()
	double StartedAt = 0.0;

	UPROPERTY()
	int32 RunsLeft = 0;
};

UCLASS(Blueprintable)
class TYPICALSHOOTER_API ARecyclingStation : public AActor, public ICargoReceiver, public INavAgentInterface
{
	GENERATED_BODY()

public:
	ARecyclingStation();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling")
	TObjectPtr<const URecyclingStationType> Type;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recycling")
	TSubclassOf<AItemsContainer> TrayClass;

	/** A robot turns round this far from the place inside. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recycling", meta = (ClampMin = "0", Units = "cm"))
	float ApproachDistance = 0.f;

	virtual bool Accepts(const UCargoComponent& Cargo) const override;
	virtual FTransform GetBayPlace() const override;
	virtual FVector GetApproach() const override;
	UFUNCTION(BlueprintPure, Category = "Recycling")
	virtual bool IsFree() const override { return !State.bProcessing; }
	virtual bool Absorb(AActor& Robot) override;

	/** No new robot can be called here; it still takes and processes those that come (R5a). */
	UFUNCTION(BlueprintPure, Category = "Recycling")
	bool IsLocked() const { return State.RunsLeft <= 0; }

	UFUNCTION(BlueprintPure, Category = "Recycling")
	int32 GetRunsLeft() const { return State.RunsLeft; }

	/** Who walks to the station walks to where it turns round. */
	virtual FVector GetNavAgentLocation() const override { return GetApproach(); }
	virtual void GetMoveGoalReachTest(const AActor* MovingActor, const FVector& MoveOffset, FVector& GoalOffset, float& GoalRadius, float& GoalHalfHeight) const override;

	/** Finds and claims go through it: one place, at the bay. */
	USmartObjectComponent& GetPlace() const { return *Place; }

	/** Server. */
	AItemsContainer* GetTray() const { return Tray; }

	/** Every machine: it grinds since Elapsed s. bInstant: nobody saw it begin. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Recycling")
	void OnProcessingStarted(float Elapsed, bool bInstant);

	/** Every machine: it stands still. bInstant: as it was found. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Recycling")
	void OnProcessingFinished(bool bInstant);

	/** Every machine: so many robots can still be called for; 0 = locked. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Recycling")
	void OnRunsLeftChanged(int32 RunsLeft, bool bInstant);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Finish();
	/** As many of the items made as fit into the tray; the rest waits for room. */
	void FillTray();
	/** Server: the state is another one now. */
	void Changed(const FRecyclingStationState& Before);
	void ShowAll();
	void ShowChange(const FRecyclingStationState& Before);

	UFUNCTION()
	void OnRep_State(const FRecyclingStationState& Before);

	UPROPERTY(VisibleAnywhere, Category = "Recycling")
	TObjectPtr<USceneComponent> Bay;

	UPROPERTY(VisibleAnywhere, Category = "Recycling")
	TObjectPtr<USmartObjectComponent> Place;

	UPROPERTY(VisibleAnywhere, Category = "Recycling")
	TObjectPtr<USceneComponent> TrayPlace;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	FRecyclingStationState State;

	UPROPERTY(Transient)
	TObjectPtr<AItemsContainer> Tray;

	/** In the bay until it is processed. */
	UPROPERTY(Transient)
	TObjectPtr<AActor> Inside;

	/** Being processed, and what was not enough for an item so far. */
	TArray<FCargoUnits> Cargo;

	/** Made, without a place in the tray yet. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const UItemDefinition>> Waiting;
	bool bFillingTray = false;
	/** A client: the server has told its state; what comes later happens before its eyes. */
	bool bTold = false;
};

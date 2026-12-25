// The cab of an elevator shaft (LevelGenerationRules A2, A3, A4b): a hex platform at the door's floor and a gate in the
// shaft's doorway. A ride is simulated: the platform never moves, a tube with light bars scrolls around it and the gate
// is shut; the level can change around the cab meanwhile. The server starts a ride (replicated). The platform, the gate and
// the tube are its blueprint's (BP_GreyRoom_ElevatorCab, NoConstantsInCode R7g); every machine shows the ride itself.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelElevatorCab.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelElevatorCab : public ALevelTileActor
{
	GENERATED_BODY()

public:
	ALevelElevatorCab();

	/** Face of the shaft's doorway (yaw 60 * face); INDEX_NONE = no gate. Set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_DoorFace, Category = "Elevator")
	int32 DoorFace = INDEX_NONE;

	/** Speed of the simulated ride, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator", meta = (ClampMin = 0, Units = "cm/s"))
	float Speed = 0.f;

	/** A ride lasts at least this long: the next level is built during it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator", meta = (ClampMin = 0, Units = "s"))
	float MinRideDuration = 0.f;

	/** Server: a ride from From to To (virtual heights above the door's floor: where the cab "is" in its shaft), now. */
	void StartRide(float From, float To);
	/** Server: the cab "is" at Height in its shaft, not riding. */
	void RestAt(float Height);

	/** Where the cab "is" in its shaft (virtual, above the door's floor), cm; the platform itself stays at the door. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	float GetRideOffset() const;

	/** While riding nobody may leave: the gate is to be shut. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool IsRiding() const;

	/** Seconds the current (or last) ride takes. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	float GetRideDuration() const;

	/** How far what repeats every Spacing cm in the shaft has moved past the cab: against the cab's way, within one Spacing. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	float GetShaftScroll(float Spacing) const;

	/** The shaft has a doorway for the gate. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	bool HasDoor() const { return DoorFace != INDEX_NONE; }

	/** Turns a gate made for the +X face to the doorway. */
	UFUNCTION(BlueprintPure, Category = "Elevator")
	FRotator GetDoorRotation() const;

	/** Every machine: a ride began or ended. bInstant: the cab just appeared, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Elevator")
	void OnRideChanged(bool bNowRiding, bool bInstant);

	/** Every machine: the face of its doorway is known. */
	UFUNCTION(BlueprintNativeEvent, Category = "Elevator")
	void OnDoorFaceChanged();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_DoorFace();

	/** Tells of a ride that began or ended since the last call. */
	void UpdateRide();
	double GetTime() const;

	UPROPERTY(Replicated)
	float RideFrom = 0.f;

	UPROPERTY(Replicated)
	float RideTo = 0.f;

	/** Server time the current ride started; negative = resting at RideTo. */
	UPROPERTY(Replicated)
	double RideStartTime = -1.;

	/** What OnRideChanged told last. */
	bool bToldRiding = false;
};

// The cab of an elevator shaft (LevelGenerationRules A2, A3): a hex platform that carries the players in and out of a
// level, a gate in the shaft's doorway while the platform is not at the door's floor. The server starts a ride
// (replicated); every machine moves the platform itself.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelElevatorCab.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelElevatorCab : public AActor
{
	GENERATED_BODY()

public:
	ALevelElevatorCab();

	/** Hex tile size of the shaft cell (flat to flat), cm; set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Elevator", meta = (ClampMin = 100, Units = "cm"))
	float TileSize = 800.f;

	/** Height of a layer: the gate's height, cm; set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Elevator", meta = (ClampMin = 100, Units = "cm"))
	float LayerHeight = 600.f;

	/** Face of the shaft's doorway (yaw 60 * face); INDEX_NONE = no gate. Set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Elevator")
	int32 DoorFace = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator", meta = (ClampMin = 10, Units = "cm/s"))
	float Speed = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator")
	TSoftObjectPtr<UMaterialInterface> PlatformMaterial;

	/** Server: the platform rides from From to To (heights above the door's floor), starting now. */
	void StartRide(float From, float To);
	/** Server: the platform stands at Height (above the door's floor). */
	void RestAt(float Height);

	/** Platform top above the door's floor (the actor's location), cm. */
	float GetPlatformHeight() const;
	bool IsRiding() const;
	/** Seconds the current (or last) ride takes. */
	float GetRideDuration() const;
	/** The gate in the doorway is shut: during a ride and while the platform is not at the door's floor. */
	bool IsGateShut() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostNetReceive() override;

private:
	/** Sizes the platform slabs to the tile (the platform's top is its origin) and puts the gate in the doorway. */
	void UpdateLayout();
	/** Moves the platform to its height, shuts / opens the gate. */
	void UpdateMotion();
	double GetTime() const;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TObjectPtr<USceneComponent> Platform;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TArray<TObjectPtr<UStaticMeshComponent>> PlatformParts;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TObjectPtr<UStaticMeshComponent> Gate;

	UPROPERTY(Replicated)
	float RideFrom = 0.f;

	UPROPERTY(Replicated)
	float RideTo = 0.f;

	/** Server time the current ride started; negative = resting at RideTo. */
	UPROPERTY(Replicated)
	double RideStartTime = -1.;

	static constexpr int32 PlatformPartCount = 3;
	static constexpr float PlatformThickness = 20.f;
	static constexpr float GateThickness = 20.f;
};

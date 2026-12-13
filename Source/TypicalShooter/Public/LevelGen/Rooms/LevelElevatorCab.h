// The cab of an elevator shaft (LevelGenerationRules A2, A3, A4b): a hex platform at the door's floor and a gate in the
// shaft's doorway. A ride is simulated: the platform never moves, a tube with light bars scrolls around it and the gate
// is shut; the level can change around the cab meanwhile. The server starts a ride (replicated); every machine scrolls
// the tube itself.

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

	/** Height of a layer: the gate's and the tube's height, cm; set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Elevator", meta = (ClampMin = 100, Units = "cm"))
	float LayerHeight = 600.f;

	/** Face of the shaft's doorway (yaw 60 * face); INDEX_NONE = no gate. Set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Elevator")
	int32 DoorFace = INDEX_NONE;

	/** Speed of the simulated ride, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator", meta = (ClampMin = 10, Units = "cm/s"))
	float Speed = 400.f;

	/** A ride lasts at least this long: the next level is built during it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator", meta = (ClampMin = 0, Units = "s"))
	float MinRideDuration = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator")
	TSoftObjectPtr<UMaterialInterface> PlatformMaterial;

	/** The tube's light bars: a lit theme material, glowing in BarColor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator")
	TSoftObjectPtr<UMaterialInterface> BarMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator")
	FLinearColor BarColor = FLinearColor(0.2f, 1.f, 1.f) * 4.f;

	/** Server: a ride from From to To (virtual heights above the door's floor: where the cab "is" in its shaft), now. */
	void StartRide(float From, float To);
	/** Server: the cab "is" at Height in its shaft, not riding. */
	void RestAt(float Height);

	/** Where the cab "is" in its shaft (virtual, above the door's floor), cm; the platform itself stays at the door. */
	float GetRideOffset() const;
	bool IsRiding() const;
	/** Seconds the current (or last) ride takes. */
	float GetRideDuration() const;
	/** The gate in the doorway is shut: while riding. */
	bool IsGateShut() const { return IsRiding(); }
	/** The scrolling tube is shown: while riding. */
	bool IsTubeShown() const;
	/** Offset of the tube's light bars (cm, within one bar spacing). */
	float GetTubeScroll() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostNetReceive() override;

private:
	/** Sizes the platform slabs, the gate and the tube to the tile (the platform's top is the actor's origin). */
	void UpdateLayout();
	/** Shuts / opens the gate, shows / scrolls the tube. */
	void UpdateRide();
	double GetTime() const;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TObjectPtr<USceneComponent> Platform;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TArray<TObjectPtr<UStaticMeshComponent>> PlatformParts;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TObjectPtr<UStaticMeshComponent> Gate;

	/** Wall slabs on the six faces, inside the shaft's walls. */
	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TArray<TObjectPtr<UStaticMeshComponent>> TubeWalls;

	/** Light bars on the tube walls, BarsPerFace a face; they scroll while riding. */
	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TArray<TObjectPtr<UStaticMeshComponent>> TubeBars;

	UPROPERTY(Replicated)
	float RideFrom = 0.f;

	UPROPERTY(Replicated)
	float RideTo = 0.f;

	/** Server time the current ride started; negative = resting at RideTo. */
	UPROPERTY(Replicated)
	double RideStartTime = -1.;

	static constexpr int32 PlatformPartCount = 3;
	static constexpr int32 FaceCount = 6;
	static constexpr int32 BarsPerFace = 2;
	static constexpr float PlatformThickness = 20.f;
	static constexpr float GateThickness = 20.f;
	static constexpr float TubeThickness = 10.f;
	static constexpr float BarHeight = 20.f;
};

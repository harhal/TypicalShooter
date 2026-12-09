// A lift in a shaft between two layers (LevelStructures R2a): a hex platform that carries pawns up and down, gates in
// the shaft's openings. The server decides where it goes (replicated); every machine moves the platform itself.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelLift.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UStateIndicatorComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelLift : public AActor
{
	GENERATED_BODY()

public:
	ALevelLift();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Hex tile size of the shaft cell (flat to flat), cm; set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Openings, Category = "Lift", meta = (ClampMin = 100, Units = "cm"))
	float TileSize = 800.f;

	/** Height of the upper floor above the lower one; set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Openings, Category = "Lift", meta = (ClampMin = 100, Units = "cm"))
	float Rise = 600.f;

	/** A pawn stands on the platform this long before it goes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lift", meta = (ClampMin = 0, Units = "s"))
	float Delay = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lift", meta = (ClampMin = 0.1, Units = "s"))
	float TravelTime = 2.f;

	/** A pawn this close (horizontally) to the other floor's opening calls the platform. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lift", meta = (ClampMin = 0, Units = "cm"))
	float CallRadius = 300.f;

	/**
	 * Server, before FinishSpawning: open faces of the shaft on the lower and upper floor (bit F = face F, yaw 60 * F);
	 * every opening gets a gate.
	 */
	void SetOpenings(int32 InLowerMask, int32 InUpperMask);

	/** Platform top above the lower floor. */
	float GetPlatformHeight() const;

	/** 0 / 1 while the platform rests at a floor, INDEX_NONE during a ride. */
	int32 GetRestingFloor() const;

	/** Open faces of Floor (0 lower, 1 upper): bit F = face F. */
	int32 GetOpenMask(int32 Floor) const { return Floor == 0 ? LowerMask : UpperMask; }

	/** Whether Floor's openings are shut (the platform is not there). */
	bool IsGateBlocking(int32 Floor) const;

	/** The gate of Floor's Face (hidden and passable for a face without an opening). */
	UStaticMeshComponent* GetGate(int32 Floor, int32 Face) const { return Gates[Floor * FaceCount + Face]; }

	/** Lamp rows over the first opening of the lower / upper floor (StateIndicators R6). */
	TArray<UStateIndicatorComponent*> GetIndicators() const { return { LowerLamps, UpperLamps }; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lift")
	TSoftObjectPtr<UMaterialInterface> PlatformMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lift")
	TSoftObjectPtr<UMaterialInterface> GateMaterial;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	/** Server: sends the platform when a rider has stood long enough, or calls it to a pawn at the other opening. */
	void UpdateServer(float DeltaSeconds);
	void StartMove(int32 Floor);
	bool IsPawnOnPlatform() const;
	bool IsPawnAtOpening(int32 Floor) const;
	double GetTime() const;
	/** Middle of Face's side on Floor, local. */
	FVector GetOpening(int32 Floor, int32 Face) const;
	/** Places the platform parts and the gates. */
	void UpdateLayout();
	/** Moves the platform to its height and shuts / opens the gates. */
	void UpdateMotion();
	/** Shows and blocks the gates of open faces on floors the platform is not at; bForce = also the unchanged ones. */
	void UpdateGates(bool bForce);
	/** Puts each floor's lamp row over its first opening. */
	void PlaceLamps();

	UFUNCTION()
	void OnRep_Openings();

	UPROPERTY(VisibleAnywhere, Category = "Lift")
	TObjectPtr<USceneComponent> Platform;

	UPROPERTY(VisibleAnywhere, Category = "Lift")
	TArray<TObjectPtr<UStaticMeshComponent>> PlatformParts;

	UPROPERTY(VisibleAnywhere, Category = "Lift")
	TObjectPtr<UStateIndicatorComponent> LowerLamps;

	UPROPERTY(VisibleAnywhere, Category = "Lift")
	TObjectPtr<UStateIndicatorComponent> UpperLamps;

	/** Gates[Floor * FaceCount + Face]. */
	UPROPERTY(VisibleAnywhere, Category = "Lift")
	TArray<TObjectPtr<UStaticMeshComponent>> Gates;

	UPROPERTY(ReplicatedUsing = OnRep_Openings)
	int32 LowerMask = 1;

	UPROPERTY(ReplicatedUsing = OnRep_Openings)
	int32 UpperMask = 1 << 3;

	/** The floor the platform goes to (or rests at). */
	UPROPERTY(Replicated)
	int32 TargetFloor = 0;

	/** Server time the current ride started; negative = resting. */
	UPROPERTY(Replicated)
	double MoveStartTime = -1.;

	/** Server: how long a rider has stood on the resting platform. */
	float StandTime = 0.f;

	/** Server: riders that came with the platform must step off before it goes again. */
	bool bWaitForEmpty = false;

	static constexpr int32 FaceCount = 6;
	static constexpr float PlatformThickness = 20.f;
	static constexpr float GateThickness = 20.f;
	/** How far feet may be off the platform / floor to count as standing there. */
	static constexpr float StandTolerance = 60.f;
	/** Lamp rows: above a doorway-high opening, a bit outside the shaft. */
	static constexpr float LampHeight = 320.f;
	static constexpr float LampOut = 30.f;
};

// The imp drone's flight in the active mode (enemy tactics R15), pure: it heads for a hover point near the target that
// weaves smoothly in height (within the corridor above the floor) and sideways; the velocity turns towards the desired one
// at a limited acceleration (no jerks). Walls are avoided locally - a sweep ahead finds one and the course slides along
// it - with no flying navigation.

#pragma once

#include "CoreMinimal.h"
#include "ImpDroneFlight.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FImpDroneFlightSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "1", Units = "CentimetersPerSecond"))
	float Speed = 0.f;

	/** How fast the velocity may change: the smoothness of the flight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "1"))
	float Acceleration = 0.f;

	/** Height corridor of the drone's centre above the floor under it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0", Units = "cm"))
	float MinHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0", Units = "cm"))
	float MaxHeight = 0.f;

	/** Seconds of one up-and-down weave. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0.1"))
	float HeightPeriod = 0.f;

	/** Seconds of one side-to-side weave, and how far to each side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0.1"))
	float SidePeriod = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0", Units = "cm"))
	float SideAmplitude = 0.f;

	/** Without the dash it hangs about this far from the target (horizontal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0", Units = "cm"))
	float HoverDistance = 0.f;

	/** Speed per cm of distance to the hover point, 1/s: how smoothly it slows down near it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0"))
	float ApproachGain = 0.f;

	/** The floor is looked for this far down; without one it flies above the target's feet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	/** A course keeping less than this share of its speed along a wall counts as head-on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Walls", meta = (ClampMin = "0", ClampMax = "1"))
	float HeadOnShare = 0.f;

	/** Push out of the wall, share of the speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Walls", meta = (ClampMin = "0", ClampMax = "1"))
	float PushShare = 0.f;

	/** Drifting sideways slower than this does not pick the side to go around a wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Walls", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float MinDriftSpeed = 0.f;

	/** The sweep for walls looks this far ahead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight", meta = (ClampMin = "0", Units = "cm"))
	float LookAhead = 0.f;
};

namespace ImpDroneFlight
{
	struct FInput
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FVector Target = FVector::ZeroVector;
		/** Height of the floor under the drone. */
		float FloorZ = 0.f;
		/** Seconds since it took off. */
		float Time = 0.f;
		/** Per drone, radians: drones in a group weave out of step. */
		float Phase = 0.f;
	};

	/** The weaving hover point: HoverDistance from the target on the drone's side, swung sideways, its height in the corridor. */
	TYPICALSHOOTER_API FVector DesiredPoint(const FInput& In, const FImpDroneFlightSettings& Settings);

	/** Towards the desired point, slowing down close to it, at most Speed. */
	TYPICALSHOOTER_API FVector DesiredVelocity(const FInput& In, const FImpDroneFlightSettings& Settings);

	/** Desired with its part into a wall (WallNormal points out of it) removed, kept at its speed: a course head-on into
	 *  the wall slides to SideHint's side (> 0: along WallNormal x Up), a glancing one keeps its own side. */
	TYPICALSHOOTER_API FVector Avoid(const FVector& Desired, const FVector& WallNormal, float SideHint, const FImpDroneFlightSettings& Settings);

	/** Velocity turned towards Desired by at most Acceleration * DeltaTime. */
	TYPICALSHOOTER_API FVector Step(const FVector& Velocity, const FVector& Desired, float Acceleration, float DeltaTime);
}

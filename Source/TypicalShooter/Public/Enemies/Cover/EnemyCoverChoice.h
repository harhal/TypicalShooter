// Which cover spot an enemy takes (enemy tactics R8). A spot qualifies when it is in the enemy's band, faces away from
// the target (the target within ProtectAngle behind the cover), and the world checks pass: the cover itself blocks the
// line from the target's eyes to the hidden enemy, and the spot is on the navmesh with a path to it. The best one has
// the lowest score: off-sector angle + walk length - bonus when the target is in sight from a peek point.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Cover/EnemyCoverSubsystem.h"
#include "EnemyCoverChoice.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyCoverScoreSettings
{
	GENERATED_BODY()

	/** The target may be this far off straight behind the cover (seen from the spot). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float ProtectAngle = 0.f;

	/** Score per 180 degrees off the role's sector. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0"))
	float SectorWeight = 0.f;

	/** Score per TravelDistance of walk. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0"))
	float TravelWeight = 0.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "1", Units = "cm"))
	float TravelDistance = 0.f;

	/** Score taken off when the target is in sight from a peek point. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0"))
	float PeekSightBonus = 0.f;

	/** Eyes of a hidden enemy above the floor: crouched behind a half cover / standing behind a full one. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", Units = "cm"))
	float HiddenEyeHeightLow = 0.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", Units = "cm"))
	float HiddenEyeHeightHigh = 0.f;

	/** Eyes of a peeking enemy above the floor. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", Units = "cm"))
	float PeekEyeHeight = 0.f;

	/** The navmesh is looked for this far around a spot, cm. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover")
	FVector SpotNavExtent = FVector::ZeroVector;

	/** ... and around the enemy: its location is its capsule's centre, or in the air after a spawn. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover")
	FVector SelfNavExtent = FVector::ZeroVector;
};

struct FEnemyCoverRequest
{
	FVector Self = FVector::ZeroVector;
	FVector Target = FVector::ZeroVector;
	FVector TargetEyes = FVector::ZeroVector;
	float MinDistance = 0.f;
	float MaxDistance = 0.f;
	/** Low covers do not do. */
	bool bHighOnly = false;
	/** Yaw around the target the coordinator gave the enemy. */
	TOptional<float> SectorYaw;
	/** Ignored by the line checks (the target's own pawn). */
	const AActor* TargetActor = nullptr;
};

namespace EnemyCoverChoice
{
	/** Lower is better; unset: out of the band, not facing away from the target or too low. */
	TYPICALSHOOTER_API TOptional<float> Score(const FEnemyCoverSpot& Spot, const FEnemyCoverRequest& Request, bool bPeekSeesTarget,
		const FEnemyCoverScoreSettings& Settings);

	/**
	 * The best candidate passing Check (world checks; may move the spot, e.g. onto the navmesh, and tells whether the
	 * target is in sight from a peek point). Check runs only on candidates that pass Score, best first.
	 */
	TYPICALSHOOTER_API TOptional<FEnemyCoverCandidate> PickBest(const TArray<FEnemyCoverCandidate>& Candidates,
		const FEnemyCoverRequest& Request, const FEnemyCoverScoreSettings& Settings,
		TFunctionRef<bool(FEnemyCoverCandidate&, bool& bOutPeekSees)> Check);

	/** Index of the first of Spot's peek points (eyes at PeekEyeHeight) with a free line to TargetEyes; INDEX_NONE: none. */
	TYPICALSHOOTER_API int32 FindVisiblePeek(const UWorld& World, const FEnemyCoverSpot& Spot, const FVector& TargetEyes,
		const AActor* Requester, const AActor* TargetActor, const FEnemyCoverScoreSettings& Settings);

	/** PickBest over the registry's free spots for Requester, with line of sight and navmesh checks. */
	TYPICALSHOOTER_API TOptional<FEnemyCoverCandidate> FindBest(UWorld& World, const AActor* Requester, const FEnemyCoverRequest& Request,
		const FEnemyCoverScoreSettings& Settings);
}

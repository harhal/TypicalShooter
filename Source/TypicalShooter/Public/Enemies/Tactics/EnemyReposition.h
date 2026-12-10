// When an enemy leaves its stand point (enemy tactics R1): only for a named reason. Urgent reasons act at once; the
// others wait until the enemy has held its point for MinHoldTime. Pure logic; the controller fills the input.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyRoleStand.h"
#include "EnemyReposition.generated.h"

/** Why an enemy picks a new stand point; in priority order after None / NoStandPoint. */
UENUM(BlueprintType)
enum class EEnemyRepositionReason : uint8
{
	None,
	/** It has no stand point yet. */
	NoStandPoint,
	/** Urgent: a hit staggered it (R3). */
	Staggered,
	/** Urgent: its cover was destroyed (R7). */
	CoverDestroyed,
	/** Urgent: its health fell below the retreat threshold (R4). */
	Wounded,
	/** Urgent: hit recently while out of cover and without a token; it heads for cover (R4). */
	UnderFire,
	/** Urgent: the target sees it behind its cover (R11). */
	CoverFlanked,
	/** After the hold time: the coordinator gave it another role or sector. */
	AssignmentChanged,
	/** After the hold time: the target moved, the stand point is out of the band (beyond the tolerance). */
	OutOfBand,
	/** After the hold time: it has not seen the target for LostSightTime. */
	LostSight,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyRepositionSettings
{
	GENERATED_BODY()

	/** A reached stand point is held at least this long, unless an urgent reason comes. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reposition", meta = (ClampMin = "0", Units = "s"))
	float MinHoldTime = 3.f;

	/** The target out of sight this long is a reason to move. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reposition", meta = (ClampMin = "0", Units = "s"))
	float LostSightTime = 1.5f;

	/** The stand point may lie this far outside the band before it counts as out of band. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reposition", meta = (ClampMin = "0", Units = "cm"))
	float BandTolerance = 150.f;
};

struct FEnemyRepositionInput
{
	bool bHasStandPoint = false;
	/** At the stand point (not walking to it). */
	bool bArrived = false;
	double ArrivedTime = 0.0;
	double Now = 0.0;
	/** The enemy's band for its role. */
	FEnemyDistanceBand Band;
	/** Horizontal distance from the target to the stand point. */
	float StandPointDistance = 0.f;
	bool bSeesTarget = true;
	/** When it last lost sight of the target (valid while !bSeesTarget). */
	double LostSightSince = 0.0;
	bool bAssignmentChanged = false;
	/** The point was picked before the coordinator gave a role: the first role replaces it without the hold time. */
	bool bProvisional = false;
	bool bCoverFlanked = false;
	bool bCoverDestroyed = false;
	bool bWounded = false;
	bool bUnderFire = false;
	bool bStaggered = false;
	/** At a cover spot: hidden, not seeing the target is expected (it peeks to shoot, R10). */
	bool bInCover = false;
};

namespace EnemyReposition
{
	/** None = keep the stand point (and keep walking to it). */
	TYPICALSHOOTER_API EEnemyRepositionReason Decide(const FEnemyRepositionInput& Input, const FEnemyRepositionSettings& Settings);

	/** Acts at once, regardless of the hold time (and of the repath interval while walking). */
	TYPICALSHOOTER_API bool IsUrgent(EEnemyRepositionReason Reason);

	TYPICALSHOOTER_API FString GetReasonName(EEnemyRepositionReason Reason);
}

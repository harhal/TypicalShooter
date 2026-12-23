// Project-wide enemy group coordination settings (Project Settings -> Game -> Enemy Coordination).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Enemies/Coordination/EnemyRole.h"
#include "Enemies/Coordination/EnemyRoleStand.h"
#include "Enemies/Coordination/EnemySectors.h"
#include "Enemies/Coordination/EnemyTokenCount.h"
#include "Enemies/Coordination/EnemyTokenPool.h"
#include "Enemies/Cover/EnemyCoverChoice.h"
#include "Enemies/Cover/EnemyCoverSpots.h"
#include "Enemies/Tactics/EnemyReposition.h"
#include "Enemies/Tactics/EnemyThreat.h"
#include "EnemyCoordinationSettings.generated.h"

/** Looks of the coordination debug drawing (TypicalShooter.Enemies.Debug.Coordination 1). */
USTRUCT()
struct TYPICALSHOOTER_API FEnemyCoordinationDebugSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0", Units = "cm"))
	float ViewConeLength = 0.f;

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0"))
	float StandPointLineThickness = 0.f;

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0", Units = "cm"))
	float WaypointRadius = 0.f;

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0"))
	int32 WaypointSegments = 0;

	/** Above the enemy's centre. */
	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0", Units = "cm"))
	float LabelHeight = 0.f;

	/** {0} = role, {1} = tactical state. */
	UPROPERTY(EditAnywhere, Category = "Debug")
	FString LabelFormat;

	/** The same for an enemy with an attack token. */
	UPROPERTY(EditAnywhere, Category = "Debug")
	FString TokenLabelFormat;
};

/** Where enemies may stand and appear. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyPlacementSettings
{
	GENERATED_BODY()

	/** Free space around the capsule at a stand point. */
	UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float ClearanceMargin = 0.f;

	/** How far the navmesh may be from a stand point; small across, so a point outside the arena does not snap to its edge. */
	UPROPERTY(EditAnywhere, Category = "Placement")
	FVector NavExtent = FVector::ZeroVector;

	/** A blocked stand point is tried again turned around the target in steps of this angle. */
	UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float SweepStepDegrees = 0.f;

	/** The next waypoint of an arc is picked this long before the acceptance radius, so the enemy keeps running. */
	UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float WaypointLead = 0.f;

	/** Farther than the acceptance radius by this much still counts as standing on the peek point. */
	UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float ArrivalTolerance = 0.f;

	/** Enemies appear this high above the floor. */
	UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float SpawnLift = 0.f;

	/** Random points tried for one with room for the capsule. */
	UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0"))
	int32 SpawnTries = 0;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Enemy Coordination"))
class TYPICALSHOOTER_API UEnemyCoordinationSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Attack tokens for a group of GroupSize enemies. Bonus: extra tokens by the group's level (UEnemyLevelSettings::GetTokenBonus). */
	int32 GetTokenCount(int32 GroupSize, int32 Bonus = 0) const;

	/** Groups are recomputed this often (and at once on register / death / target change). */
	UPROPERTY(Config, EditAnywhere, Category = "Groups", meta = (ClampMin = "0.05", Units = "s"))
	float UpdateInterval = 0.f;

	/** How many enemies of one target group may attack at once. */
	UPROPERTY(Config, EditAnywhere, Category = "Tokens", meta = (ShowOnlyInnerProperties))
	FEnemyTokenCountSettings Tokens;

	/** How long a token is held and when it passes on. */
	UPROPERTY(Config, EditAnywhere, Category = "Tokens")
	FEnemyTokenRotationSettings TokenRotation;

	/** Wanted share of each role in a target group. */
	UPROPERTY(Config, EditAnywhere, Category = "Roles")
	FEnemyRoleWeights RoleWeights;

	/** Distance band of each role (an enemy class may override them: AEnemyCharacter::RoleBandOverrides). */
	UPROPERTY(Config, EditAnywhere, Category = "Roles")
	FEnemyRoleBands RoleBands;

	/** Sectors around the target; flankers stay out of its view. */
	UPROPERTY(Config, EditAnywhere, Category = "Sectors", meta = (ShowOnlyInnerProperties))
	FEnemySectorSettings Sectors;

	/** When an enemy leaves its stand point (enemy tactics R1). */
	UPROPERTY(Config, EditAnywhere, Category = "Tactics", meta = (ShowOnlyInnerProperties))
	FEnemyRepositionSettings Reposition;

	/** Where enemies stand next to arena cover (enemy tactics R6). */
	UPROPERTY(Config, EditAnywhere, Category = "Cover", meta = (ShowOnlyInnerProperties))
	FEnemyCoverSpotSettings CoverSpots;

	/** Which cover spot an enemy takes (enemy tactics R8). */
	UPROPERTY(Config, EditAnywhere, Category = "Cover", meta = (ShowOnlyInnerProperties))
	FEnemyCoverScoreSettings CoverScore;

	/** Wounded enemies retreat (enemy tactics R4). */
	UPROPERTY(Config, EditAnywhere, Category = "Tactics", meta = (ShowOnlyInnerProperties))
	FEnemyThreatSettings Threat;

	UPROPERTY(Config, EditAnywhere, Category = "Placement", meta = (ShowOnlyInnerProperties))
	FEnemyPlacementSettings Placement;

	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (ShowOnlyInnerProperties))
	FEnemyCoordinationDebugSettings Debug;
};

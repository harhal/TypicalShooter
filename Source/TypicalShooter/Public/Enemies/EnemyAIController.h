// AI controller of AEnemyCharacter. Runs the behaviour StateTree (UStateTreeAIComponent); the StateTree tasks call the
// small steps below every tick: track the target, keep the distance band, shoot when visible.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Enemies/Coordination/EnemyRole.h"
#include "Enemies/Cover/EnemyCoverSpots.h"
#include "Enemies/Cover/EnemyCoverUse.h"
#include "Enemies/EnemyPositioning.h"
#include "Enemies/Tactics/EnemyTacticalState.h"
#include "Math/RandomStream.h"
#include "EnemyAIController.generated.h"

class AEnemyCharacter;
class UStateTree;
class UStateTreeAIComponent;

/** Distance band and movement tuning of the "keep distance" task. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyStandSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance", meta = (ClampMin = 0))
	float MinDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance", meta = (ClampMin = 0))
	float MaxDistance = 0.f;

	/** Random turn of the stand point around the target, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance", meta = (ClampMin = 0, ClampMax = 180))
	float JitterDegrees = 0.f;

	/** Random turn around the target when coming closer without line of sight, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Distance", meta = (ClampMin = 0, ClampMax = 180))
	float FlankDegrees = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = 0))
	float AcceptanceRadius = 0.f;

	/** A stand point further around the target than this is reached via arc waypoints within the band, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = 5, ClampMax = 180))
	float ArcStepDegrees = 0.f;

	/** While walking, a reason to pick another stand point is acted on at most this often (the target moves too). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = 0.1))
	float RepathInterval = 0.f;
};

UCLASS()
class TYPICALSHOOTER_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	AActor* GetTarget() const { return Target; }

	/** Target = the director's choice (nearest player pawn); look at it. */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	void UpdateTarget();

	/** Fire while the target is in range and visible from the muzzle. */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	void UpdateFire();

	/** Can attack InTarget from where it is: from a peek point when settled in cover (enemy tactics R10). */
	bool CanAttackFromPosition(const AActor* InTarget) const;

	/**
	 * Keep within the distance band of the target: walk to the stand point and hold it; pick a new one only for a reason
	 * (EnemyReposition::Decide, R1). Returns true when a new move was started.
	 */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	bool UpdatePosition(const FEnemyStandSettings& Settings);

	/** Last chosen stand point. */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	FVector GetStandPoint() const { return StandPoint; }

	/** Where the enemy is walking right now: the stand point, or an arc waypoint around the target on the way to it. */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	FVector GetMoveGoal() const { return MoveGoal; }

	/** What the enemy is doing now (R2). */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	EEnemyTacticalState GetTacticalState() const { return TacticalState; }

	/** Why it picked its current stand point (R1, R2). */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	EEnemyRepositionReason GetLastRepositionReason() const { return LastRepositionReason; }

	/** Role the director gave this enemy; false when it is not coordinated (no target). */
	bool GetCoordinatedRole(EEnemyRole& OutRole) const;

	/** Active StateTree states, root first (debugging, tests). */
	TArray<FName> GetActiveStateNames() const;

	/** The director lets this enemy attack now (attack token of its group). */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	bool HasAttackToken() const;

	/** It has the token, is not hidden behind its cover and not staggered: an attack may start now. */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	bool MayAttack() const;

	/** Stand still without the token while staggered; false: it is not (any more). */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	bool StandStaggered();

	/** Give the attack token back (leaving combat); the director hands it to someone else. */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	void ReleaseAttackToken();

	/** Stop firing, moving and looking at the target; gives the attack token back. */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	void StopCombat();

	/** Run its enemy's behaviour tree, unless the enemy is in its materialization circle; the circle starts it then. */
	void StartBehavior();

	/** Leave the fight and do nothing until StartBehavior. */
	void StopBehavior();

	/** Stop walking for now (a StateTree state change, an attack): the walk to the stand point goes on at the next
	 *  UpdatePosition - standing still short of the point is not an arrival. */
	void InterruptMove();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	AEnemyCharacter* GetEnemy() const;
	void MoveToStandPoint(const FEnemyStandSettings& Settings);
	FVector ChooseMoveGoal(const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings) const;
	/** Role band, waiting behaviour and sector from the director, when it coordinates this enemy. */
	void ApplyCoordination(FEnemyStandQuery& Query) const;
	/** Stand point filter: on the navmesh (snapped onto it) and with room for the capsule next to level geometry. */
	bool AcceptStandPoint(FVector& Point) const;
	/** Snaps Point onto the navmesh; false if it is off the navmesh (outside the arena, inside a wall). */
	bool ProjectToNavigation(FVector& Point, bool& bOutOnNavmesh) const;

	// Holding the stand point (EnemyAIControllerHold.cpp, enemy tactics R1 / R2).
	FEnemyStandQuery MakeStandQuery(const FEnemyStandSettings& Settings) const;
	void TrackSight(bool bSees, double Now);
	/** Becoming wounded is a reason to move once (R4); a retreating enemy keeps to the far edge of its band. */
	void TrackRetreat();
	void ApplyRetreat(FEnemyStandQuery& Query) const;

	// Cover (enemy tactics R4, R7-R9), EnemyAIControllerCover.cpp.
	/** The class's CoverUse for its coordinated role (Never without one). */
	EEnemyCoverUse GetCoverUse() const;
	/** The class's CoverUse for its role says hide now. */
	bool WantsCover() const;
	/** Hit recently, out of cover, no token, cover allowed under threat, not yet reacted to this fire. */
	bool IsUnderFireReaction() const;
	/** Forgets the reaction once the fire stops. */
	void TrackFire();
	/** The best free cover spot for Query, reserved; false: none (and nothing reserved). */
	bool TryCoverPoint(const FEnemyStandQuery& Query, FVector& OutPoint);
	void ReleaseCover();
	/** Its cover spot is gone (the cover broke). */
	bool IsCoverLost() const;
	/** Hidden in cover and the target sees its eyes: since when (R11). */
	void TrackFlank(double Now);
	bool IsCoverFlanked(double Now) const;
	/** Settled in cover: hidden without the token, peeking with it (EnemyAIControllerPeek.cpp, R10). */
	void UpdateCoverPose(const FEnemyStandSettings& Settings);
	int32 FindVisiblePeek(const AActor* InTarget) const;
	bool IsSettledInCover() const { return bInCover && bArrived; }
	float GetMoveAcceptanceRadius(const FEnemyStandSettings& Settings) const;
	/** Walks on to the next arc waypoint; notes the arrival at the stand point. */
	void AdvanceMove(const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings, double Now);
	FEnemyRepositionInput MakeRepositionInput(const FEnemyStandQuery& Query, double Now) const;
	bool IsStandPointOutsideSector(const FEnemyStandQuery& Query) const;
	/** New stand point for Reason; when none is better, holds where it stands. true = a move was started. */
	bool PickStandPoint(const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings, EEnemyRepositionReason Reason, double Now);
	void HoldHere(double Now);
	/** Staggered (R3): stands still without the token; the stagger is a reason to pick a point once it ends. */
	void HoldStaggered();
	void StartMoveTo(const FVector& Point, const FEnemyStandQuery& Query, const FEnemyStandSettings& Settings, EEnemyRepositionReason Reason);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStateTreeAIComponent> StateTreeAI;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Target;

	FVector StandPoint = FVector::ZeroVector;
	FVector MoveGoal = FVector::ZeroVector;
	double LastStandChoiceTime = -1.0;
	EEnemyTacticalState TacticalState = EEnemyTacticalState::Idle;
	EEnemyRepositionReason LastRepositionReason = EEnemyRepositionReason::None;
	bool bHasStandPoint = false;
	bool bArrived = false;
	/** Stopped on the way (InterruptMove): walk on, this is not the arrival. */
	bool bMoveInterrupted = false;
	double ArrivedTime = 0.0;
	bool bSeesTarget = true;
	bool bStaggerPending = false;
	bool bRetreating = false;
	bool bWoundPending = false;
	/** The stand point is a reserved cover spot. */
	bool bInCover = false;
	bool bUnderFireHandled = false;
	FEnemyCoverSpot CoverSpot;
	TOptional<double> SeenInCoverSince;
	double LostSightSince = 0.0;
	/** Role it had when it picked the stand point; another role is a reason to move. */
	TOptional<EEnemyRole> StandRole;
	FRandomStream Random;
};

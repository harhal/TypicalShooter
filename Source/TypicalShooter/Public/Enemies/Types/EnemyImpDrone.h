// The kamikaze enemy, "imp drone" (enemy tactics R15): a small demon drone. Stealthy at first, it sneaks on the ground
// (Pressure / Flank, out of the target's view by the flank sector); close to the target or hurt it takes off (active), and
// with the attack token in dash reach it dashes and explodes. Killed, it explodes after a short fuse; a hit on its tank
// (core weak spot, R25) detonates it at once. The blast hurts everyone in the radius - the player and other enemies.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/ImpDroneFlight.h"
#include "Enemies/Types/ImpDroneMode.h"
#include "EnemyImpDrone.generated.h"

class UEnemyTelegraphComponent;
enum class EEnemyTelegraphKind : uint8;

UCLASS()
class TYPICALSHOOTER_API AEnemyImpDrone : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyImpDrone();

	/** Stealthy until the target is this close (or it is hurt). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone", meta = (ClampMin = "0", Units = "cm"))
	float ActivateDistance = 0.f;

	/** Killed, it explodes after this many seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone", meta = (ClampMin = "0"))
	float DeathFuseTime = 0.f;

	/** Glow of the tank while stealthy / dashing, times its glow in the active mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Look", meta = (ClampMin = "0"))
	float StealthTankGlow = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Look", meta = (ClampMin = "0"))
	float DashTankGlow = 0.f;

	/** Groups of the look's parts: shown while stealthy, shown after, lit up by the mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Look")
	FName FoldedWingsGroup;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Look")
	FName OpenWingsGroup;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Look")
	FName TankGroup;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Explosion", meta = (ClampMin = "0", Units = "cm"))
	float ExplosionRadius = 0.f;

	/** Physical damage at the centre at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Explosion", meta = (ClampMin = "0"))
	float ExplosionDamage = 0.f;

	/** Share of the damage left at the edge of the radius. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Explosion", meta = (ClampMin = "0", ClampMax = "1"))
	float ExplosionEdgeShare = 0.f;

	/** The body stays this long after the explosion, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Explosion", meta = (ClampMin = "0.01"))
	float BodyAfterExplosion = 0.f;

	/** With the token it dashes at a target this close. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0", Units = "cm"))
	float DashDistance = 0.f;

	/** It hangs in the air this long before the dash (a telegraph every client sees). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0"))
	float DashWindUp = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "1", Units = "CentimetersPerSecond"))
	float DashSpeed = 0.f;

	/** The dash never lasts longer, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0.05"))
	float MaxDashTime = 0.f;

	/** Even a dash at a target right in front lasts this long, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0"))
	float MinDashTime = 0.f;

	/** The dash also ends this close to where the target stood. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0", Units = "cm"))
	float GoalReach = 0.f;

	/** The dash ends in contact this close to the target (centre to centre). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0", Units = "cm"))
	float ContactDistance = 0.f;

	/** After the dash the fuse burns this long: the time to run out of the blast. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Dash", meta = (ClampMin = "0"))
	float FuseTime = 0.f;

	/** The weaving flight of the active mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone")
	FImpDroneFlightSettings Flight;

	UFUNCTION(BlueprintPure, Category = "Enemy|Imp Drone")
	EImpDroneMode GetMode() const { return Mode; }

	/** In the air it steers itself: the AI does not move it. */
	virtual bool IsAttackLocked() const override { return Mode != EImpDroneMode::Stealth; }
	virtual void Tick(float DeltaSeconds) override;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** The tank: its core weak spot (the base class's head zone, made a core). */
	class UEnemyWeakSpotComponent* GetTankWeakSpot() const { return GetHeadWeakSpot(); }

	/** Only a dash attacks. */
	virtual bool CanAttack(const AActor* Target) const override;
	virtual void UpdateAttack(const AActor* Target, bool bMayAttack) override;
	/** Calls off a dash still hovering (back to flying); a dash under way or a lit fuse goes on. */
	virtual void StopAttack() override;
	virtual void ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	/** Server: the mode changes (Active: takes off). */
	virtual void EnterMode(EImpDroneMode NewMode);

	/** Server: blow up here now (once). */
	void Explode();

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Imp Drone")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(ReplicatedUsing = OnRep_Mode)
	EImpDroneMode Mode = EImpDroneMode::Stealth;

	UFUNCTION()
	void OnRep_Mode() { ApplyModeLook(); }

	/** Every machine: folded wings and a dim tank while stealthy, open wings and a brighter tank after (R15, R20). */
	void ApplyModeLook() const;

	TWeakObjectPtr<const AActor> AttackTarget;

	/** Server, every tick in the active mode: weave towards the target, sliding along walls ahead (EnemyImpDroneFlight.cpp). */
	void Fly(float DeltaSeconds);

	/** Server, every tick in the dash mode: hover, dash, burn the fuse (EnemyImpDroneDash.cpp). */
	void UpdateDash();
	void StartHover();
	void StartDash();
	void LightFuse();

private:
	enum class EDashStage : uint8 { None, Hover, Dashing, Fuse };

	float FindFloorZ(const AActor& Target) const;
	FVector AvoidWalls(const FVector& Desired) const;

	void HandleDied(AEnemyCharacter* Enemy);
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	bool IsHurt() const;

	bool bExploded = false;
	EDashStage DashStage = EDashStage::None;
	FVector DashGoal = FVector::ZeroVector;
	FVector DashDirection = FVector::ForwardVector;
	double DashEnd = 0.0;
	double TakeOffTime = 0.0;
	float FlightPhase = 0.f;
};

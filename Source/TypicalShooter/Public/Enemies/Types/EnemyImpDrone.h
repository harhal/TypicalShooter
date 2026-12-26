// The kamikaze enemy, "imp drone" (enemy tactics R15): a small demon drone. Stealthy at first, it sneaks on the ground
// (Pressure / Flank, out of the target's view by the flank sector); its take-off and dash are abilities (UEnemyTakeOffAbility,
// UEnemyDashAbility) its behaviour tree uses. This class carries the modes every client sees, the flight and the blast.
// Killed, it explodes after a short fuse; a hit on its tank (core weak spot, R25) detonates it at once. The blast hurts
// everyone in the radius - the player and other enemies.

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

	/** The weaving flight of the active mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone")
	FImpDroneFlightSettings Flight;

	UFUNCTION(BlueprintPure, Category = "Enemy|Imp Drone")
	EImpDroneMode GetMode() const { return Mode; }

	/** Server: up in the air for good, weaving towards Target (its AI's target, when it has one). */
	void TakeOff(const AActor* Target);

	/** Server: what it does now; every client shows it. */
	void SetMode(EImpDroneMode NewMode);

	/** Server: the blast after Seconds; nothing puts it out. */
	void LightFuse(float Seconds);

	/** It has lost any health. */
	bool IsHurt() const;

	/** In the air it steers itself: the AI does not move it. */
	virtual bool IsAttackLocked() const override { return Mode != EImpDroneMode::Stealth; }
	virtual void Tick(float DeltaSeconds) override;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** The tank: its core weak spot (the base class's head zone, made a core). */
	class UEnemyWeakSpotComponent* GetTankWeakSpot() const { return GetHeadWeakSpot(); }

	virtual void ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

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

private:
	void FollowAITarget();
	float FindFloorZ(const AActor& Target) const;
	FVector AvoidWalls(const FVector& Desired) const;

	void HandleDied(AEnemyCharacter* Enemy);
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	bool bExploded = false;
	double TakeOffTime = 0.0;
	float FlightPhase = 0.f;
};

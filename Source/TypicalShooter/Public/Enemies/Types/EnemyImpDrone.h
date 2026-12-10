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
	float ActivateDistance = 900.f;

	/** Killed, it explodes after this many seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone", meta = (ClampMin = "0"))
	float DeathFuseTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Explosion", meta = (ClampMin = "0", Units = "cm"))
	float ExplosionRadius = 350.f;

	/** Physical damage at the centre at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Imp Drone|Explosion", meta = (ClampMin = "0"))
	float ExplosionDamage = 35.f;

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

	UPROPERTY(Replicated)
	EImpDroneMode Mode = EImpDroneMode::Stealth;

	TWeakObjectPtr<const AActor> AttackTarget;

	/** Server, every tick in the active mode: weave towards the target, sliding along walls ahead (EnemyImpDroneFlight.cpp). */
	void Fly(float DeltaSeconds);

private:
	float FindFloorZ(const AActor& Target) const;
	FVector AvoidWalls(const FVector& Desired) const;

	void HandleDied(AEnemyCharacter* Enemy);
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	bool IsHurt() const;

	bool bExploded = false;
	double TakeOffTime = 0.0;
	float FlightPhase = 0.f;
};

// The centaur's galloping ram (BossCentaur R9-R12): it paws the ground turning to the target, then gallops straight to where the target stood
// and a little further. A player in the way is hurt and thrown off, and it stops. A wall or a pillar in the way, or enough
// damage to its tanks since it began to paw, breaks the ram: it is stunned. Cover does not stop it. The order of the steps is the
// blueprint's graph.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyDashTask.h"
#include "EnemyRamAbility.generated.h"

enum class EEnemyCentaurAct : uint8;
class AEnemyCentaur;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyRamAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** Used only against a target at least this far, not wider off its nose than FrontHalfAngle. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "cm"))
	float MinRange = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float FrontHalfAngle = 0.f;

	/** Pawing the ground: the player sees it coming. It turns after the target this fast meanwhile. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "s"))
	float WindUpTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "DegreesPerSecond"))
	float WindUpTurnRate = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float GallopSpeed = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "s"))
	float AccelerationTime = 0.f;

	/** It comes to a halt this far behind where the target stood, braking over BrakeDistance. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "cm"))
	float Overrun = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "cm"))
	float BrakeDistance = 0.f;

	/** Close enough to where it wants to halt. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "cm"))
	float HaltReach = 0.f;

	/** The gallop never lasts longer. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "s"))
	float MaxGallopTime = 0.f;

	/** What it runs into: this wide, and this far before the body (the bucket). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "cm"))
	float RamWidth = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "cm"))
	float RamReach = 0.f;

	/** Physical damage at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0"))
	float RamDamage = 0.f;

	/** The push to the player hit (FPush): X along the gallop, Y up, cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram")
	FVector2D ThrowSpeed = FVector2D::ZeroVector;

	/** This much damage to the tanks breaks the ram, a share of the enemy's full health. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", ClampMax = "1"))
	float TankBreakShare = 0.f;

	/** Standing still after a gallop that was not broken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ram", meta = (ClampMin = "0", Units = "s"))
	float RecoverTime = 0.f;

	/** From now on it turns after the target, until the gallop. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Ram")
	void PawGround();

	/** The gallop, straight ahead as far as the target stands now and Overrun more. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Ram")
	FEnemyDash AimGallop();

	/** The gallop is over: nothing breaks the ram any more. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Ram")
	void Halt();

	/** The way to the target has to be free of walls and pillars. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	enum class EStep : uint8 { None, Pawing, Galloping };

	/** The boss's animation goes on to Act. */
	void Show(EEnemyCentaurAct Act, float Duration = 0.f) const;
	void TurnToTarget(AEnemyCharacter& Enemy, float DeltaSeconds) const;
	/** A wall or too much damage to the tanks: it is stunned. */
	void BreakRam(const AEnemyCharacter& Enemy);
	void RunInto(AEnemyCentaur& Centaur, float DeltaSeconds);
	void HitPlayer(const AEnemyCentaur& Centaur, APawn& Player);
	void HandleTankDamaged(float Damage);

	FVector Direction = FVector::ForwardVector;
	float TankDamage = 0.f;
	EStep Step = EStep::None;
};

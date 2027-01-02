// The lunge of AEnemyLunger (enemy tactics R14, enemy behaviour trees R4): it crouches (a telegraph every client sees), lunges in a
// straight line at where the target stood, bites if the target is still within reach and in front - a step aside dodges
// it - and stands still for RecoverTime: the moment to shoot it. The order of the steps is the blueprint's graph.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyDashTask.h"
#include "EnemyLungeAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyLungeAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** Crouch before the lunge: the player sees it coming. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0", Units = "s"))
	float WindUpTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "1", Units = "CentimetersPerSecond"))
	float LungeSpeed = 0.f;

	/** Even a lunge at a target right in front lasts this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0", Units = "s"))
	float MinLungeTime = 0.f;

	/** The lunge never lasts longer. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0.05", Units = "s"))
	float MaxLungeTime = 0.f;

	/** The lunge stops this close to where the target stood, as a share of BiteReach. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0", ClampMax = "1"))
	float LungeStopShare = 0.f;

	/** The bite reaches this far (horizontal, centre to centre) ... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0", Units = "cm"))
	float BiteReach = 0.f;

	/** ... within this half angle of the lunge's direction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float BiteHalfAngle = 0.f;

	/** Physical damage of a bite at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0"))
	float BiteDamage = 0.f;

	/** Standing still after the lunge. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunge", meta = (ClampMin = "0", Units = "s"))
	float RecoverTime = 0.f;

	/** Turn to the target and crouch. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Lunge")
	void Crouch();

	/** Aim at where the target stands now. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Lunge")
	FEnemyDash AimLunge();

	/** Bite whoever is still in front, then recover. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Lunge")
	virtual void Bite();

	/** Range is horizontal, and the way to the target has to be free; things (a station, a pile) are not bitten. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	class AEnemyLunger* GetLunger() const;

	/** Whom a bite gets now: its target, if it is still in front. */
	virtual AActor* FindBitten(const AEnemyCharacter& Enemy) const;

	/** Somebody with their middle at Place is before its jaws. */
	bool IsBeforeJaws(const AEnemyCharacter& Enemy, const FVector& Place) const;

	/** Damage is a bite's at level 1. */
	void Hurt(AActor& Bitten, float Damage) const;

	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	FVector LungeDirection = FVector::ForwardVector;
};

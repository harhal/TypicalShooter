// The melee enemy, "cyber dog" (enemy tactics R14): low and fast, it closes in (Pressure / Flank, band 0-150 cm). With the
// attack token and the target within LeapRange it crouches for WindUpTime (a telegraph every client sees), then lunges
// in a straight line at where the target stood. The bite lands only if the target is still within reach and in front at
// the end of the lunge - a step aside dodges it. After the lunge it stands still for RecoverTime: the moment to shoot it.
// Its weak spot is the head, low at the front.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyCyberDog.generated.h"

class UEnemyTelegraphComponent;
enum class EEnemyTelegraphKind : uint8;

UENUM(BlueprintType)
enum class EEnemyMeleeState : uint8
{
	Idle,
	WindUp,
	Lunge,
	Recover,
};

UCLASS()
class TYPICALSHOOTER_API AEnemyCyberDog : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyCyberDog();

	/** Lunges only at a target this close (horizontal) and in sight. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0", Units = "cm"))
	float LeapRange = 500.f;

	/** Crouch before the lunge, seconds (the player sees it coming). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0"))
	float WindUpTime = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "1", Units = "CentimetersPerSecond"))
	float LungeSpeed = 1500.f;

	/** The lunge never lasts longer, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0.05"))
	float MaxLungeTime = 0.5f;

	/** The bite reaches this far (horizontal, centre to centre) ... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0", Units = "cm"))
	float BiteReach = 130.f;

	/** ... within this half angle of the lunge's direction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float BiteHalfAngle = 50.f;

	/** Physical damage of a bite at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0"))
	float BiteDamage = 15.f;

	/** Standing still after the lunge, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0"))
	float RecoverTime = 1.2f;

	UFUNCTION(BlueprintPure, Category = "Enemy|Cyber Dog")
	EEnemyMeleeState GetMeleeState() const { return MeleeState; }

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** Within LeapRange and a Visibility line reaches it. */
	virtual bool CanAttack(const AActor* Target) const override;
	virtual void UpdateAttack(const AActor* Target, bool bMayAttack) override;
	virtual void StopAttack() override;
	virtual bool IsAttackLocked() const override { return MeleeState != EEnemyMeleeState::Idle; }
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void StartWindUp(const AActor* Target);
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	void StartLunge();
	void EndLunge();
	void Bite() const;
	double Now() const;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Cyber Dog")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	EEnemyMeleeState MeleeState = EEnemyMeleeState::Idle;
	TWeakObjectPtr<const AActor> AttackTarget;
	FVector LungeDirection = FVector::ForwardVector;
	FVector LungeGoal = FVector::ZeroVector;
	double StateEnd = 0.0;
};

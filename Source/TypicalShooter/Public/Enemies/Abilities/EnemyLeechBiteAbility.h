// The leech's answer to a shot (BloodAndLeech R7, R8): it crouches (a telegraph), jumps at where the player stood, holds on if it
// catches them, and after HoldTime bites once: the health goes past damage, so nothing is spilled, and the blood is in the tank.
// Broken before that (a stagger), it falls off with nothing. No graph: the blueprint made of it only holds the numbers.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyLeechBiteAbility.generated.h"

class AEnemyLeech;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyLeechBiteAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UEnemyLeechBiteAbility();

	/** Crouch before the jump: the player sees it coming. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech Bite", meta = (ClampMin = "0", Units = "s"))
	float WindUpTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech Bite", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float JumpSpeed = 0.f;

	/** A jump that caught nobody ends after this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech Bite", meta = (ClampMin = "0", Units = "s"))
	float JumpTime = 0.f;

	/** It catches the player this close, centre to centre. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech Bite", meta = (ClampMin = "0", Units = "cm"))
	float CatchReach = 0.f;

	/** From catching to the bite: the time to shoot it off. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech Bite", meta = (ClampMin = "0", Units = "s"))
	float HoldTime = 0.f;

	/** Only who provoked it. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	enum class EStep : uint8 { WindUp, Jump, Hold };

	void GoTo(EStep NewStep);
	void Jump(AEnemyLeech& Leech, APawn& Victim);
	void Bite(AEnemyLeech& Leech, const APawn& Victim) const;

	EStep Step = EStep::WindUp;
	float Elapsed = 0.f;
	FVector JumpDirection = FVector::ForwardVector;
};

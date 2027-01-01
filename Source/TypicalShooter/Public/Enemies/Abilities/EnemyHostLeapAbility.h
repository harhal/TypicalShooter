// The tie parasite's jump on a worker's neck (TieParasite R1): it crouches (a telegraph), then jumps at the neck and sits down if it gets
// there. A stagger on the way breaks it. No graph: the blueprint made of it only holds the numbers.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyHostLeapAbility.generated.h"

class AEnemyTieParasite;
class AOfficeWorker;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyHostLeapAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UEnemyHostLeapAbility();

	/** Crouch before the jump: the player sees it coming. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Host Leap", meta = (ClampMin = "0", Units = "s"))
	float WindUpTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Host Leap", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float JumpSpeed = 0.f;

	/** A jump that got nowhere ends after this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Host Leap", meta = (ClampMin = "0", Units = "s"))
	float JumpTime = 0.f;

	/** It holds on this close to its seat on the neck. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Host Leap", meta = (ClampMin = "0", Units = "cm"))
	float CatchReach = 0.f;

	/** Only a free worker. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	void Jump(AEnemyTieParasite& Parasite, AOfficeWorker& Worker);

	float Elapsed = 0.f;
};

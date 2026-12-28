// The centaur's slam (BossCentaur R7, R12): it swings the bucket over its head (a telegraph every client sees), brings it down on
// everybody in front, smashing cover, sends a wave along the floor and stands with the bucket down for a while: the moment to
// shoot it from the front. The order of the steps is the blueprint's graph.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemySlamAbility.generated.h"

class AEnemyShockwave;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemySlamAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** The swing: the player sees it coming. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam", meta = (ClampMin = "0", Units = "s"))
	float WindUpTime = 0.f;

	/** What the bucket comes down on: this far forward from the middle of the body, this wide. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam", meta = (ClampMin = "0", Units = "cm"))
	float StrikeLength = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam", meta = (ClampMin = "0", Units = "cm"))
	float StrikeWidth = 0.f;

	/** Physical damage of the bucket at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam", meta = (ClampMin = "0"))
	float StrikeDamage = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam")
	TSubclassOf<AEnemyShockwave> WaveClass;

	/** With the bucket on the floor after the blow. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam", meta = (ClampMin = "0", Units = "s"))
	float RecoverTime = 0.f;

	/** Used only against a target within this angle of its front: it does not turn during a slam. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Slam", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float FrontHalfAngle = 0.f;

	/** The bucket goes over the head. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Slam")
	void SwingUp();

	/** The bucket comes down: smashes cover, hurts the players there. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Slam")
	void Strike();

	/** The wave starts where the bucket hit the floor. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Slam")
	AEnemyShockwave* LaunchWave();

	/** Range is horizontal, the target is in front. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	class AEnemyCentaur* GetCentaur() const;
	/** The actors in the strike's box. */
	TArray<AActor*> FindStruck(const AEnemyCentaur& Centaur) const;
};

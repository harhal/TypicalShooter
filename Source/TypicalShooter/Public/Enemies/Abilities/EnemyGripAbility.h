// The scavenger's lunge (ServiceRobots R10, R10a, R17e): bites whoever is nearest before its jaws, not only its target. A human it does
// not bite but grips: holds them for GrindTime while the damage of a bite is spread over it, takes a bone and lets go. Damage that
// staggers it, a push or a dodge frees them earlier, then it gets nothing. The graph leads up to the bite; a grip goes on by itself and
// ends the use after RecoverTime.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Enemies/Abilities/EnemyLungeAbility.h"
#include "EnemyGripAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyGripAbility : public UEnemyLungeAbility
{
	GENERATED_BODY()

public:
	/** The length of the clip it grips with; grinds from then on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Grip", meta = (ClampMin = "0", Units = "s"))
	float GripTime = 0.f;

	/** It holds a human this long, gripping included. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Grip", meta = (ClampMin = "0", Units = "s"))
	float GrindTime = 0.f;

	/** BiteDamage comes in parts, one in this time. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Grip", meta = (ClampMin = "0", Units = "s"))
	float DamageInterval = 0.f;

	/** Farther away than this, horizontally, they are free. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Grip", meta = (ClampMin = "0", Units = "cm"))
	float LoseReach = 0.f;

	/** Portions of blood on the floor once it is done. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Grip", meta = (ClampMin = "0"))
	float SpilledBlood = 0.f;

	virtual void Bite() override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

	/** The bite has become a grip: the graph is done. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Grip")
	bool IsGripping() const { return Step != EStep::None; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual AActor* FindBitten(const AEnemyCharacter& Enemy) const override;
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	void Grip(APawn& Human);
	bool IsHeld(const AEnemyCharacter& Enemy) const;
	void Grind();
	void TakeBone(const AEnemyCharacter& Enemy) const;
	void LetGo();

	/** The human is free. */
	void Release();

	enum class EStep : uint8 { None, Holding, LetGo };

	EStep Step = EStep::None;
	TWeakObjectPtr<APawn> Victim;
	FActiveGameplayEffectHandle Hold;
	/** In this step. */
	float Elapsed = 0.f;
	float Dealt = 0.f;
};

// The hacker's channel (enemy tactics R16, enemy behaviour trees R4): after ChannelTime it
// hacks the target, in sight or not: hurts it once and applies HackEffect if set, otherwise a random working receiver slot is
// disabled for HackDuration. Enough damage to the enemy breaks it. The order of the steps is the blueprint's graph.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyChannelAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyChannelAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0.1", Units = "s"))
	float ChannelTime = 0.f;

	/** Physical damage to the target when the channel is done, at level 1 (the enemy level scales it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0"))
	float HackDamage = 0.f;

	/** Damage the enemy takes during one channel that breaks it, at level 1 (scaled like the enemy's health). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0"))
	float BreakDamage = 0.f;

	/** Applied to the target when the channel is done; none: a random working receiver slot is disabled. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel")
	TSubclassOf<UGameplayEffect> HackEffect;

	/** How long the default hack disables a slot. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", Units = "s"))
	float HackDuration = 0.f;

	/** Hurt and debuff the target. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Channel")
	void Hack();

	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;

private:
	/** The enemy took too much since the start. */
	bool IsBroken(const AEnemyCharacter& Enemy) const;
	void HurtTarget(AEnemyCharacter& Enemy, AActor& Hurt) const;

	float HealthAtStart = 0.f;
};

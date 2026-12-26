// The hacker's channel (enemy tactics R16, enemy behaviour trees R4): for ChannelTime it hurts the target in steps, done it
// hacks the target: HackEffect if set, otherwise a random working receiver slot is disabled for HackDuration. Enough
// damage to the enemy or the target out of sight for longer than the grace time break it. The order of the steps is the
// blueprint's graph.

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

	/** Physical damage per second to the target while it channels, at level 1 (the enemy level scales it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0"))
	float ChannelDamagePerSecond = 0.f;

	/** The damage is dealt in steps this far apart. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0.05", Units = "s"))
	float DamageInterval = 0.f;

	/** Damage the enemy takes during one channel that breaks it, at level 1 (scaled like the enemy's health). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0"))
	float BreakDamage = 0.f;

	/** The target may be out of sight this long without breaking the channel. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", Units = "s"))
	float GraceTime = 0.f;

	/** Applied to the target when the channel is done; none: a random working receiver slot is disabled. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel")
	TSubclassOf<UGameplayEffect> HackEffect;

	/** How long the default hack disables a slot. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", Units = "s"))
	float HackDuration = 0.f;

	/** Debuff the target. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Channel")
	void Hack();

	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;

private:
	/** The target is gone, out of sight for too long, or the enemy took too much. */
	bool IsBroken(const AEnemyCharacter& Enemy, bool bSeen, double Now) const;
	void HurtTarget(AEnemyCharacter& Enemy, AActor& Hurt) const;

	float HealthAtStart = 0.f;
	double LastSeenTime = 0.0;
	double NextDamageTime = 0.0;
};

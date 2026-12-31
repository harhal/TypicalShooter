// The hacker's channel (enemy tactics R16, enemy behaviour trees R4): after ChannelTime it
// hacks the target, in sight or not: hurts it once and applies HackEffect if set, otherwise overheats
// a random working slot of its inventory. Enough damage to the enemy or the target leaving HackRadius breaks it. The order of the steps is the blueprint's graph.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "GameplayTagContainer.h"
#include "EnemyChannelAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyChannelAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0.1", Units = "s"))
	float ChannelTime = 0.f;

	/** The channel breaks when the target gets farther than this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", Units = "cm"))
	float HackRadius = 0.f;

	/** It starts only against a target within this share of HackRadius. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", ClampMax = "1"))
	float StartShare = 0.f;

	/** Physical damage to the target when the channel is done, at level 1 (the enemy level scales it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0"))
	float HackDamage = 0.f;

	/** Damage the enemy takes during one channel that breaks it, at level 1 (scaled like the enemy's health). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0"))
	float BreakDamage = 0.f;

	/** Applied to the target when the channel is done; none: a random working slot of the inventory jams. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel")
	TSubclassOf<UGameplayEffect> HackEffect;

	/** Roles of the slots the default hack can jam. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (Categories = "Item.Role"))
	FGameplayTagContainer HackedRoles;

	/** It channels sitting: how long it gets up after a completed channel, standing where it is; the length of the clip. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", Units = "s"))
	float GetUpTime = 0.f;

	/** The same after a broken one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Channel", meta = (ClampMin = "0", Units = "s"))
	float BrokenGetUpTime = 0.f;

	/** Hurt and debuff the target. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Channel")
	void Hack();

	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual bool HoldsStill() const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	/** The enemy took too much since the start. */
	bool IsBroken(const AEnemyCharacter& Enemy) const;
	/** InTarget is within Radius of the enemy. */
	static bool IsWithin(const AEnemyCharacter& Enemy, const AActor& InTarget, float Radius);
	void HurtTarget(AEnemyCharacter& Enemy, AActor& Hurt) const;

	float HealthAtStart = 0.f;
	/** World time the enemy is on its feet again. */
	double UpAt = 0.0;
};

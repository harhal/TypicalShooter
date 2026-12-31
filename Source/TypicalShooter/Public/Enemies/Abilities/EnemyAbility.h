// Base of what an enemy can do (enemy behaviour trees R4-R7): a server ability the behaviour tree uses by its asset tag.
// The blueprint's graph orders the steps, subclasses give it the commands and hold the numbers. The pause after a use
// counts from its end, done or broken; a stagger lets no use start.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "EnemyAbility.generated.h"

class AEnemyCharacter;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API UEnemyAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UEnemyAbility();

	/** An attack: the group hands its attack token to an enemy whose attack reaches the target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	bool bAttack = true;

	/** The enemy stops for it, and the AI does not walk it meanwhile. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	bool bStandsStill = true;

	/** Used only against a target this close; 0: at any distance. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0", Units = "cm"))
	float Range = 0.f;

	/** Used only against a target the enemy sees. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	bool bNeedsSight = false;

	/** Seconds from the end of a use, done or broken, to the next one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 0.f;

	/** The enemy has it during the cooldown. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	FGameplayTag CooldownTag;

	/** Would a use of it by Enemy reach Target from where they stand; says nothing about the cooldown. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* Target) const;

	/** Whom the next use is against. */
	void SetTarget(AActor* NewTarget) { Target = NewTarget; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	AActor* GetTarget() const { return Target.Get(); }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	AEnemyCharacter* GetEnemy() const;

	/** The last use came to its end; false: it was broken. */
	bool WasCompleted() const { return bCompleted; }

	/** The enemy stands where it is because of it: during a use, a subclass may hold it longer. */
	virtual bool HoldsStill() const { return bStandsStill && IsActive(); }

	/** Server, every frame of a use: what goes on meanwhile. */
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) {}

	/** How long a pause of Seconds after the attack lasts in the enemy's phase. */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	float ScalePause(float Seconds) const;

	/** End the use as broken. */
	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void Break();

	virtual const FGameplayTagContainer* GetCooldownTags() const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	/** A use starts, before the graph's first step. */
	virtual void OnStarted(AEnemyCharacter& Enemy) {}

	/** A use is over: take back what it still shows or holds. */
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) {}

	/** From now on the enemy does not turn after its target, or does again; it turns again after the use in any case. */
	void HoldFacing(bool bHold) const;

	/** Nothing of the level between the enemy's eyes and Seen. */
	static bool Sees(const AEnemyCharacter& Enemy, const AActor& Seen);

	/** Nothing of the level between the enemy's body and the target's: a dash gets there. */
	static bool IsWayFree(const AEnemyCharacter& Enemy, const AActor& InTarget);

private:
	TWeakObjectPtr<AActor> Target;
	bool bCompleted = false;
	/** GetCooldownTags hands out a pointer. */
	mutable FGameplayTagContainer CooldownTags;
};

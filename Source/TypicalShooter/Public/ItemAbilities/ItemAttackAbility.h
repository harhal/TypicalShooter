// Attack of a weapon item (ItemUpgrades R15-R19): bursts of shots with the numbers its build has at the moment of the shot. Every
// shot heats the weapon's slot; a jammed weapon does not fire. Goes on while the input is held.

#pragma once

#include "ItemAbilities/ItemAbility.h"
#include "Shooting/BurstSchedule.h"
#include "Shooting/ShotPattern.h"
#include "Shooting/WeaponSpread.h"
#include "ItemAttackAbility.generated.h"

class AShotProjectile;

UCLASS()
class TYPICALSHOOTER_API UItemAttackAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	UItemAttackAbility();

	/** One projectile per point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	FShotPattern Pattern;

	/** An upgrade may replace it (FItemProjectile, R11). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	TSubclassOf<AShotProjectile> ProjectileClass;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	/** The item works in a slot that is not jammed. */
	bool CanFire() const;
	void StartBurst();
	void FireNextShot();
	void OnBurstIntervalElapsed();
	void FireShot();
	void Finish();
	void SetTimer(float Delay, void (UItemAttackAbility::*Callback)());

	FBurstSchedule Burst;
	FWeaponSpread Spread;
	FTimerHandle Timer;
};

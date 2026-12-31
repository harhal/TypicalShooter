// Attack by attributes (enemies): fires bursts of projectile shots using the slot's attack attributes (WeaponStats). Runs on the
// server; stays active through the burst interval and repeats bursts while input is held.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Shooting/AttackTypes.h"
#include "Shooting/BurstSchedule.h"
#include "Shooting/ShotPattern.h"
#include "Shooting/WeaponSpread.h"
#include "AttackGameplayAbility.generated.h"

class AShotProjectile;

UCLASS()
class TYPICALSHOOTER_API UAttackGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UAttackGameplayAbility();

	/** Which attack attributes this ability uses. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	EAttackSlot Slot = EAttackSlot::Primary;

	/** One projectile per point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	FShotPattern Pattern;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	TSubclassOf<AShotProjectile> ProjectileClass;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	void StartBurst();
	void FireNextShot();
	void OnBurstIntervalElapsed();

	void FireShot();
	/** Spawns the shot's projectiles towards the aim point, the whole pattern deviated by up to SpreadDegrees. */
	void SpawnProjectiles(const FAttackStats& Stats, float SpreadDegrees) const;

	void Finish();
	void SetTimer(float Delay, void (UAttackGameplayAbility::*Callback)());

	FBurstSchedule Burst;
	/** Spread of this weapon (one ability instance per actor). */
	FWeaponSpread Spread;
	FTimerHandle Timer;
};

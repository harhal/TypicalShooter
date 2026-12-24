// Weapon attack: fires bursts of projectile shots using the slot's attack attributes (the receiver base) changed by
// the character stats (WeaponStats). Runs on the server; stays active through the burst interval and repeats bursts while input is held.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Shooting/AttackTypes.h"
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

	/** One projectile per point: the receiver's ability defines its pattern (power grid R14b). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	FShotPattern Pattern;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	TSubclassOf<AShotProjectile> ProjectileClass;

	/** A weapon receiver fires only with rounds in its magazine (power sources R10); an attack granted otherwise (enemies)
	 *  has no magazine. */
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** The attack granted by SourceObject has rounds: a receiver item with a stored charge, or no receiver item at all. */
	static bool HasRounds(const UObject* SourceObject);

private:
	void StartBurst();
	void FireNextShot();
	void OnBurstIntervalElapsed();

	/** Spawns the pattern's projectiles and spends a round of the magazine (power sources R10). */
	void FireShot();
	/** Rounds left: a receiver item with a stored charge, or no receiver item at all (no magazine). */
	bool HasRounds() const;
	/** Spawns the shot's projectiles towards the aim point, the whole pattern deviated by up to SpreadDegrees. */
	void SpawnProjectiles(const FAttackStats& Stats, float SpreadDegrees) const;
	/** Asks the avatar's kick component to kick the aim (R12). */
	void KickAim(const FAttackStats& Stats) const;
	/** Plays Action.Fire on the avatar's UCharacterActionAnimComponent (locomotion: shot animation). */
	void PlayFireAction() const;

	void Finish();
	void SetTimer(float Delay, void (UAttackGameplayAbility::*Callback)());

	int32 ShotsLeftInBurst = 0;
	/** World time the next shot is due at. */
	double NextShotTime = 0.0;
	/** Spread of this weapon (one ability instance per actor). */
	FWeaponSpread Spread;
	FTimerHandle Timer;
};

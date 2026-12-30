// Attack of a weapon item (ItemUpgrades R15-R19): bursts of shots with the numbers its build has at the moment of the shot. Every
// shot heats the weapon's slot; a jammed weapon does not fire. Goes on while the input is held.

#pragma once

#include "ItemAbilities/ItemAbility.h"
#include "Shooting/BurstSchedule.h"
#include "Shooting/ShotExplosion.h"
#include "Shooting/ShotPattern.h"
#include "Shooting/WeaponSpread.h"
#include "ItemAttackAbility.generated.h"

class AShotProjectile;
struct FItemBuildValues;
struct FShotVolley;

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

	/** How the shots explode if the item has an explosion radius. An upgrade may replace it (FItemExplosion, R11). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack", meta = (ExcludeBaseStruct))
	TInstancedStruct<FExplosionBehavior> Explosion;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual int32 FireFrom_Implementation(const FVector& Location, const TArray<FVector>& Directions, AActor* Ignored) override;

public:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	/** The item works in a slot that is not jammed and has the power it needs. */
	bool CanFire() const;
	void StartBurst();
	void FireNextShot();
	void OnBurstIntervalElapsed();
	void FireShot();
	/** The next shot with the numbers and the replacements of the build, without the spread. */
	FShotVolley MakeVolley(const FItemBuildValues& Values) const;
	/** Listens to the projectiles of a shot. */
	void Follow(const TArray<AShotProjectile*>& Shots);
	void HandleShotHit(const AShotProjectile& Shot, const FHitResult& Hit);
	void Finish();
	void SetTimer(float Delay, void (UItemAttackAbility::*Callback)());

	FBurstSchedule Burst;
	FWeaponSpread Spread;
	FTimerHandle Timer;
};

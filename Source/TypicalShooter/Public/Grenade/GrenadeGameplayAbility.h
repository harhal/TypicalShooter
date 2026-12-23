// Grenade ability of a grenade receiver (receiver abilities R4, R5, R13, R16): a press throws a series of throws, each
// one grenade per pattern point along the aim with a fresh snapshot; every throw is a use the feeding sources pay for;
// the grenade slot then cools down (Grenade Cooldown stat). Server only; the receiver item is the spec's source object.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Grenade/GrenadeTypes.h"
#include "GrenadeGameplayAbility.generated.h"

class AGrenadeProjectile;

UCLASS()
class TYPICALSHOOTER_API UGrenadeGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UGrenadeGameplayAbility();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade")
	TSubclassOf<AGrenadeProjectile> GrenadeClass;

	/** Grenades appear this far from the muzzle along their direction, cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = 0))
	float SpawnDistance = 0.f;

	/** The throw aims at what the thrower looks at within this distance, cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = 1))
	float AimRange = 0.f;

	/** Not while the grenade slot cools down. */
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Grenade base of the receiver item granting the ability (null if it has none). */
	static const FGrenadeParams* FindParams(const UObject* ReceiverItem);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	void ThrowNext();
	/** One throw: a grenade per pattern point. */
	void ThrowOnce(const FGrenadeParams& Params);
	void Finish();

	int32 ThrowsLeft = 0;
	/** A series started on the server: its end spends the receiver's stored charge (power sources R11). */
	bool bSeriesStarted = false;
	FTimerHandle Timer;
};

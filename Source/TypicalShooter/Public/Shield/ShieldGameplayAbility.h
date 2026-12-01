// Shield ability of a shield receiver (receiver abilities R4, R5, R17): Q / LB raises the shield with the receiver's
// base changed by the shield stats; not while it is up or the shield slot cools down. The activation is a use of the
// receiver. Server only, instant; the receiver item is the spec's source object.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Shield/ShieldTypes.h"
#include "ShieldGameplayAbility.generated.h"

UCLASS()
class TYPICALSHOOTER_API UShieldGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UShieldGameplayAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/** Shield base of the receiver item granting the ability (null if it has none). */
	static const FShieldParams* FindParams(const UObject* ReceiverItem);
};

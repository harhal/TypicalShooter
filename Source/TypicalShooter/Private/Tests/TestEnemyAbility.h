// Test-only enemy ability with fixed numbers: an attack within 1000 cm that lasts until the test ends it.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "NativeGameplayTags.h"
#include "TestEnemyAbility.generated.h"

namespace TestEnemyTags
{
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown);
}

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestEnemyAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UTestEnemyAbility();

	/** Ends the use in progress as done. */
	void Complete();

	int32 Started = 0;
	int32 Broken = 0;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override { ++Started; }
	virtual void OnEnded(AEnemyCharacter& Enemy, const bool bBroken) override { Broken += bBroken ? 1 : 0; }
};

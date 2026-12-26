#include "Tests/TestEnemyAbility.h"

namespace TestEnemyTags
{
	UE_DEFINE_GAMEPLAY_TAG(Ability, "Test.Enemy.Ability");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown, "Test.Enemy.Cooldown");
}

UTestEnemyAbility::UTestEnemyAbility()
{
	SetAssetTags(FGameplayTagContainer(TestEnemyTags::Ability));
	CooldownTag = TestEnemyTags::Cooldown;
	Cooldown = 2.f;
	Range = 1000.f;
	bNeedsSight = true;
}

void UTestEnemyAbility::Complete()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}

void UTestEnemyAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

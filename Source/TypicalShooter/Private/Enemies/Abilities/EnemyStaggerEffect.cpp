#include "Enemies/Abilities/EnemyStaggerEffect.h"

#include "Enemies/Abilities/EnemyTags.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UEnemyStaggerEffect::UEnemyStaggerEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	FSetByCallerFloat Duration;
	Duration.DataTag = EnemyTags::Data_Duration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(Duration);

	UTargetTagsGameplayEffectComponent* Tags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("Tags"));
	GEComponents.Add(Tags);
	FInheritedTagContainer Granted;
	Granted.AddTag(EnemyTags::State_Staggered);
	Tags->SetAndApplyTargetTagChanges(Granted);
}

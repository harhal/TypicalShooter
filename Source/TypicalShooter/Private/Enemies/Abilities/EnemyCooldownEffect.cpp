#include "Enemies/Abilities/EnemyCooldownEffect.h"

#include "Enemies/Abilities/EnemyTags.h"

UEnemyCooldownEffect::UEnemyCooldownEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	FSetByCallerFloat Duration;
	Duration.DataTag = EnemyTags::Data_Duration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(Duration);
}
